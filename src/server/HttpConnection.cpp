#include "HttpConnection.h"
#include "../utils/Logger.h"
#include <sstream>
#include <fstream>
#include <sys/stat.h>

#ifdef _WIN32
#include <io.h>
#define F_OK 0
#define access _access
#else
#include <unistd.h>
#endif

HttpConnection::HttpConnection(int clientFd, Router& router)
    : clientFd(clientFd), router(router) {}

HttpConnection::~HttpConnection() {
#ifdef _WIN32
    closesocket(clientFd);
#else
    close(clientFd);
#endif
}

void HttpConnection::handle() {
    try {
        std::string requestStr = readRequest();
        if (requestStr.empty()) {
            return;
        }

        LOG_DEBUG("Request: " + requestStr.substr(0, 100) + "...");

        HttpRequest request;
        if (!request.parse(requestStr)) {
            HttpResponse response;
            response.setStatusCode(HttpResponse::BAD_REQUEST);
            response.setPlainBody("Bad Request");
            sendResponse(response);
            return;
        }

        HttpResponse response;

        // 检查是否是静态文件请求
        std::string path = request.getPath();
        if (path == "/" || path.find('.') != std::string::npos) {
            serveStaticFile(path, response);
        } else {
            // 路由处理
            if (!router.route(request, response)) {
                response.setStatusCode(HttpResponse::NOT_FOUND);
                response.setPlainBody("Not Found");
            }
        }

        sendResponse(response);

    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Connection error: ") + e.what());
        HttpResponse response;
        response.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
        response.setPlainBody("Internal Server Error");
        sendResponse(response);
    }
}

std::string HttpConnection::readRequest() {
    std::string request;
    char buffer[4096];
    int bytesRead;

    // 读取请求头
    bool headerComplete = false;
    std::string header;

    while (!headerComplete) {
        bytesRead = recv(clientFd, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead <= 0) {
            return "";
        }

        buffer[bytesRead] = '\0';
        header += buffer;

        // 检查是否收到完整的HTTP头（空行分隔）
        if (header.find("\r\n\r\n") != std::string::npos) {
            headerComplete = true;
        }
    }

    // 解析Content-Length
    size_t contentLength = 0;
    size_t pos = header.find("Content-Length: ");
    if (pos != std::string::npos) {
        pos += 16;
        size_t end = header.find("\r\n", pos);
        contentLength = std::stoul(header.substr(pos, end - pos));
    }

    // 读取body
    size_t headerEnd = header.find("\r\n\r\n") + 4;
    std::string body;

    if (contentLength > 0) {
        size_t bodyRead = header.length() - headerEnd;
        if (bodyRead < contentLength) {
            // 还需要继续读取body
            int remaining = contentLength - bodyRead;
            char* bodyBuffer = new char[remaining + 1];

            int totalRead = 0;
            while (totalRead < remaining) {
                bytesRead = recv(clientFd, bodyBuffer + totalRead, remaining - totalRead, 0);
                if (bytesRead <= 0) break;
                totalRead += bytesRead;
            }

            bodyBuffer[totalRead] = '\0';
            body = std::string(bodyBuffer, totalRead);
            delete[] bodyBuffer;
        } else {
            body = header.substr(headerEnd, contentLength);
        }
    }

    return header + body;
}

void HttpConnection::sendResponse(const HttpResponse& response) {
    std::string responseStr = response.toString();
    send(clientFd, responseStr.c_str(), responseStr.length(), 0);
}

void HttpConnection::serveStaticFile(const std::string& path, HttpResponse& response) {
    std::string filePath = "web" + (path == "/" ? "/index.html" : path);

    // 安全检查，防止目录遍历
    if (filePath.find("..") != std::string::npos) {
        response.setStatusCode(HttpResponse::FORBIDDEN);
        response.setPlainBody("Forbidden");
        return;
    }

    // 检查文件是否存在
    if (access(filePath.c_str(), F_OK) != 0) {
        response.setStatusCode(HttpResponse::NOT_FOUND);
        response.setPlainBody("File Not Found");
        return;
    }

    std::string content = readFile(filePath);
    if (content.empty()) {
        response.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
        response.setPlainBody("Error reading file");
        return;
    }

    std::string ext = getFileExtension(filePath);
    if (ext == "html") {
        response.setHtmlBody(content);
    } else if (ext == "css") {
        response.setBody(content);
        response.setHeader("Content-Type", "text/css");
    } else if (ext == "js") {
        response.setBody(content);
        response.setHeader("Content-Type", "application/javascript");
    } else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "gif") {
        response.setBody(content);
        if (ext == "png") response.setHeader("Content-Type", "image/png");
        else if (ext == "jpg" || ext == "jpeg") response.setHeader("Content-Type", "image/jpeg");
        else if (ext == "gif") response.setHeader("Content-Type", "image/gif");
    } else {
        response.setPlainBody(content);
    }

    response.setStatusCode(HttpResponse::OK);
}

std::string HttpConnection::getFileExtension(const std::string& path) {
    size_t dotPos = path.find_last_of('.');
    if (dotPos != std::string::npos) {
        return path.substr(dotPos + 1);
    }
    return "";
}

std::string HttpConnection::readFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return "";
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}