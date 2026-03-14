#ifndef HTTPSERVER_H
#define HTTPSERVER_H

#include "Router.h"
#include "../utils/ThreadPool.h"
#include <string>
#include <memory>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#endif

class HttpServer {
public:
    HttpServer(const std::string& address, int port, int threadCount = 4);
    ~HttpServer();

    bool init();
    void start();
    void stop();

    Router& getRouter() { return router; }

private:
    std::string address;
    int port;
    int threadCount;
    int serverFd;
    bool running;

    Router router;
    std::unique_ptr<ThreadPool> threadPool;

    void acceptConnections();
};

#endif