#ifndef HTTPCONNECTION_H
#define HTTPCONNECTION_H

#include "HttpRequest.h"
#include "HttpResponse.h"
#include "Router.h"
#include <memory>
#include <functional>

#ifdef _WIN32
#include <winsock2.h>
#else
#include <sys/socket.h>
#include <unistd.h>
#endif

class HttpConnection {
public:
    HttpConnection(int clientFd, Router& router);
    ~HttpConnection();

    void handle();

private:
    int clientFd;
    Router& router;

    std::string readRequest();
    void sendResponse(const HttpResponse& response);
    void serveStaticFile(const std::string& path, HttpResponse& response);
    std::string getFileExtension(const std::string& path);
    std::string readFile(const std::string& path);
};

#endif