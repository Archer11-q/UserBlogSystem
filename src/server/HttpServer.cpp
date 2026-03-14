#include "HttpServer.h"
#include "HttpConnection.h"
#include "../utils/Logger.h"
#include <cstring>

#ifdef _WIN32
#pragma comment(lib, "ws2_32.lib")
#endif

HttpServer::HttpServer(const std::string& address, int port, int threadCount)
    : address(address), port(port), threadCount(threadCount), serverFd(-1), running(false) {
    threadPool = std::make_unique<ThreadPool>(threadCount);
}

HttpServer::~HttpServer() {
    stop();
}

bool HttpServer::init() {
#ifdef _WIN32
    // Windows下初始化Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        LOG_ERROR("WSAStartup failed");
        return false;
    }
#endif

    // 创建socket
    serverFd = socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd < 0) {
        LOG_ERROR("Failed to create socket");
        return false;
    }

    // 设置socket选项，允许地址重用
    int opt = 1;
    if (setsockopt(serverFd, SOL_SOCKET, SO_REUSEADDR,
                   reinterpret_cast<const char*>(&opt), sizeof(opt)) < 0) {
        LOG_ERROR("Failed to set socket options");
        return false;
    }

    // 绑定地址
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = inet_addr(address.c_str());
    serverAddr.sin_port = htons(port);

    if (bind(serverFd, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        LOG_ERROR("Failed to bind to " + address + ":" + std::to_string(port));
        return false;
    }

    // 监听
    if (listen(serverFd, SOMAXCONN) < 0) {
        LOG_ERROR("Failed to listen");
        return false;
    }

    LOG_INFO("Server initialized on " + address + ":" + std::to_string(port));
    return true;
}

void HttpServer::start() {
    if (serverFd < 0) {
        LOG_ERROR("Server not initialized");
        return;
    }

    running = true;
    LOG_INFO("Server started");

    acceptConnections();
}

void HttpServer::acceptConnections() {
    while (running) {
        struct sockaddr_in clientAddr;
        socklen_t clientAddrLen = sizeof(clientAddr);

        int clientFd = accept(serverFd, (struct sockaddr*)&clientAddr, &clientAddrLen);
        if (clientFd < 0) {
            if (running) {
                LOG_ERROR("Failed to accept connection");
            }
            continue;
        }

        char clientIp[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &(clientAddr.sin_addr), clientIp, INET_ADDRSTRLEN);
        LOG_INFO("New connection from " + std::string(clientIp) + ":" + std::to_string(ntohs(clientAddr.sin_port)));

        // 使用线程池处理连接
        threadPool->enqueue([this, clientFd]() {
            HttpConnection connection(clientFd, this->router);
            connection.handle();
        });
    }
}

void HttpServer::stop() {
    running = false;
    if (serverFd >= 0) {
#ifdef _WIN32
        closesocket(serverFd);
#else
        close(serverFd);
#endif
        serverFd = -1;
    }

#ifdef _WIN32
    WSACleanup();
#endif

    LOG_INFO("Server stopped");
}