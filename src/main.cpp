#include "server/HttpServer.h"
#include "handler/UserHandler.h"
#include "handler/ArticleHandler.h"
#include "database/ConnectionPool.h"
#include "utils/Logger.h"
#include <iostream>
#include <signal.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

bool g_running = true;

void signalHandler(int signal) {
    std::cout << "Received signal " << signal << ", shutting down..." << std::endl;
    g_running = false;
}

void setupSignals() {
#ifdef _WIN32
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
#else
    struct sigaction sa;
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;

    sigaction(SIGINT, &sa, nullptr);
    sigaction(SIGTERM, &sa, nullptr);
#endif
}

int main(int argc, char* argv[]) {
    // 初始化日志
    Logger::getInstance().init("blogserver.log");
    Logger::getInstance().setLogLevel(INFO);

    LOG_INFO("Starting Blog System Server...");

    // 设置信号处理
    setupSignals();

    // 读取配置文件
    std::string dbHost = "localhost";
    std::string dbUser = "root";
    std::string dbPassword = "password";
    std::string dbName = "blogdb";
    int dbPort = 3306;
    std::string serverAddress = "0.0.0.0";
    int serverPort = 8080;
    int threadCount = 4;

    // 简单命令行参数解析
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            serverPort = std::stoi(argv[++i]);
        } else if (arg == "--address" && i + 1 < argc) {
            serverAddress = argv[++i];
        } else if (arg == "--threads" && i + 1 < argc) {
            threadCount = std::stoi(argv[++i]);
        } else if (arg == "--db-host" && i + 1 < argc) {
            dbHost = argv[++i];
        } else if (arg == "--db-user" && i + 1 < argc) {
            dbUser = argv[++i];
        } else if (arg == "--db-password" && i + 1 < argc) {
            dbPassword = argv[++i];
        } else if (arg == "--db-name" && i + 1 < argc) {
            dbName = argv[++i];
        }
    }

    LOG_INFO("Configuration: ");
    LOG_INFO("  Server: " + serverAddress + ":" + std::to_string(serverPort));
    LOG_INFO("  Threads: " + std::to_string(threadCount));
    LOG_INFO("  Database: " + dbHost + ":" + std::to_string(dbPort) + "/" + dbName);

    // 初始化数据库连接池
    DBConfig dbConfig;
    dbConfig.host = dbHost;
    dbConfig.user = dbUser;
    dbConfig.password = dbPassword;
    dbConfig.database = dbName;
    dbConfig.port = dbPort;
    dbConfig.charset = "utf8mb4";

    if (!ConnectionPool::getInstance().init(dbConfig, 10)) {
        LOG_ERROR("Failed to initialize database connection pool");
        return 1;
    }

    LOG_INFO("Database connection pool initialized");

    // 初始化处理器
    UserHandler::init();
    ArticleHandler::init();

    // 创建HTTP服务器
    HttpServer server(serverAddress, serverPort, threadCount);

    // 设置路由
    auto& router = server.getRouter();

    // 用户相关路由
    router.addPost("/api/register", UserHandler::handleRegister);
    router.addPost("/api/login", UserHandler::handleLogin);
    router.addGet("/api/profile", UserHandler::handleGetProfile);
    router.addPut("/api/profile", UserHandler::handleUpdateProfile);
    router.addPost("/api/logout", UserHandler::handleLogout);

    // 文章相关路由
    router.addPost("/api/articles", ArticleHandler::handleCreateArticle);
    router.addGet("/api/articles", ArticleHandler::handleGetArticles);
    router.addGet("/api/articles/{id}", ArticleHandler::handleGetArticle);
    router.addPut("/api/articles/{id}", ArticleHandler::handleUpdateArticle);
    router.addDelete("/api/articles/{id}", ArticleHandler::handleDeleteArticle);
    router.addGet("/api/user/articles", ArticleHandler::handleGetUserArticles);

    // 设置404处理
    router.setNotFoundHandler([](const HttpRequest& req, HttpResponse& res) {
        res.setStatusCode(HttpResponse::NOT_FOUND);
        res.setJsonBody(R"({"error":"Endpoint not found"})");
    });

    LOG_INFO("Routes configured");

    // 初始化服务器
    if (!server.init()) {
        LOG_ERROR("Failed to initialize server");
        return 1;
    }

    LOG_INFO("Server initialized successfully");
    std::cout << "Server running at http://" << serverAddress << ":" << serverPort << std::endl;
    std::cout << "Press Ctrl+C to stop" << std::endl;

    // 启动服务器
    server.start();

    // 等待停止信号
    while (g_running) {
#ifdef _WIN32
        Sleep(100);
#else
        sleep(1);
#endif
    }

    // 清理
    server.stop();
    ConnectionPool::getInstance().destroy();

    LOG_INFO("Server stopped");
    return 0;
}