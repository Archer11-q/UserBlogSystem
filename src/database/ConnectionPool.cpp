#include "ConnectionPool.h"
#include "../utils/Logger.h"
#include <chrono>
#include<iostream>

ConnectionPool& ConnectionPool::getInstance() {
    static ConnectionPool instance;
    return instance;
}

bool ConnectionPool::init(const DBConfig& cfg, int maxConnections) {
    config = cfg;
    maxConn = maxConnections;
    
    for (int i = 0; i < maxConn; ++i) {
        MYSQL* conn = createConnection();
        if (!conn) {
            LOG_ERROR("Failed to create initial connection");
            return false;
        }
        connections.push(conn);
    }
    
    initialized = true;
    LOG_INFO("Connection pool initialized with " + std::to_string(maxConn) + " connections");
    return true;
}

MYSQL* ConnectionPool::createConnection() {
    MYSQL* conn = mysql_init(nullptr);
    if (!conn) {
        LOG_ERROR("MySQL init failed");
        return nullptr;
    }

    unsigned int timeout = 5;
    mysql_options(conn, MYSQL_OPT_CONNECT_TIMEOUT, &timeout);
    mysql_options(conn, MYSQL_SET_CHARSET_NAME, config.charset.c_str());

    if (!mysql_real_connect(conn, config.host.c_str(), config.user.c_str(),
                            config.password.c_str(), config.database.c_str(),
                            config.port, nullptr, 0)) {
        LOG_ERROR(std::string("MySQL connect failed: ") + mysql_error(conn));
        mysql_close(conn);
        return nullptr;
    }

    return conn;
}

std::shared_ptr<MYSQL> ConnectionPool::getConnection() {
    if (!initialized) {
        throw std::runtime_error("Connection pool not initialized");
    }

    std::unique_lock<std::mutex> lock(queueMutex);
    condition.wait_for(lock, std::chrono::seconds(5), [this] {
        return !connections.empty();
    });

    if (connections.empty()) {
        LOG_WARNING("Connection pool timeout, waiting for connection");
        return nullptr;
    }

    MYSQL* conn = connections.front();
    connections.pop();

    if (!validateConnection(conn)) {
        LOG_WARNING("Invalid connection, creating new one");
        mysql_close(conn);
        conn = createConnection();
    }

    return std::shared_ptr<MYSQL>(conn, [this](MYSQL* conn) {
        this->releaseConnection(std::shared_ptr<MYSQL>(conn, [](MYSQL*){}));
    });
}

void ConnectionPool::releaseConnection(std::shared_ptr<MYSQL> conn) {
    std::lock_guard<std::mutex> lock(queueMutex);
    connections.push(conn.get());
    condition.notify_one();
}

bool ConnectionPool::validateConnection(MYSQL* conn) {
    if (!conn) return false;
    return mysql_ping(conn) == 0;
}

void ConnectionPool::destroy() {
    std::lock_guard<std::mutex> lock(queueMutex);
    while (!connections.empty()) {
        MYSQL* conn = connections.front();
        connections.pop();
        mysql_close(conn);
    }
    initialized = false;
    LOG_INFO("Connection pool destroyed");
}

ConnectionPool::~ConnectionPool() {
    destroy();
}
