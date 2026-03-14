#ifndef CONNECTIONPOOL_H
#define CONNECTIONPOOL_H

#include <string>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <memory>
#include <mysql/mysql.h>

struct DBConfig {
    std::string host;
    std::string user;
    std::string password;
    std::string database;
    unsigned int port;
    std::string charset;
};

class ConnectionPool {
public:
    static ConnectionPool& getInstance();
    bool init(const DBConfig& config, int maxConnections = 10);
    std::shared_ptr<MYSQL> getConnection();
    void releaseConnection(std::shared_ptr<MYSQL> conn);
    void destroy();

private:
    ConnectionPool() = default;
    ~ConnectionPool();
    ConnectionPool(const ConnectionPool&) = delete;
    ConnectionPool& operator=(const ConnectionPool&) = delete;

    MYSQL* createConnection();
    bool validateConnection(MYSQL* conn);

    DBConfig config;
    int maxConn;
    std::queue<MYSQL*> connections;
    std::mutex queueMutex;
    std::condition_variable condition;
    bool initialized = false;
};

#endif