#include "HttpResponse.h"
#include <ctime>

HttpResponse::HttpResponse() : statusCode(OK) {
    // 设置默认headers
    setHeader("Server", "BlogSystem/1.0");
    setHeader("Connection", "close");
    
    // 设置当前时间
    time_t now = time(nullptr);
    char dateBuf[100];
    strftime(dateBuf, sizeof(dateBuf), "%a, %d %b %Y %H:%M:%S GMT", gmtime(&now));
    setHeader("Date", dateBuf);
}

void HttpResponse::setStatusCode(StatusCode code) {
    statusCode = code;
}

void HttpResponse::setHeader(const std::string& key, const std::string& value) {
    headers[key] = value;
}

void HttpResponse::setBody(const std::string& body) {
    this->body = body;
    setHeader("Content-Length", std::to_string(body.length()));
}

void HttpResponse::setJsonBody(const std::string& json) {
    setBody(json);
    setHeader("Content-Type", "application/json");
}

void HttpResponse::setHtmlBody(const std::string& html) {
    setBody(html);
    setHeader("Content-Type", "text/html");
}

void HttpResponse::setPlainBody(const std::string& text) {
    setBody(text);
    setHeader("Content-Type", "text/plain");
}

std::string HttpResponse::toString() const {
    std::ostringstream response;
    
    // 状态行
    response << "HTTP/1.1 " << statusCode << " " << getStatusText() << "\r\n";
    
    // Headers
    for (const auto& header : headers) {
        response << header.first << ": " << header.second << "\r\n";
    }
    
    // 空行分隔headers和body
    response << "\r\n";
    
    // Body
    response << body;
    
    return response.str();
}

std::string HttpResponse::getStatusText() const {
    switch (statusCode) {
        case OK: return "OK";
        case BAD_REQUEST: return "Bad Request";
        case UNAUTHORIZED: return "Unauthorized";
        case FORBIDDEN: return "Forbidden";
        case NOT_FOUND: return "Not Found";
        case INTERNAL_SERVER_ERROR: return "Internal Server Error";
        default: return "Unknown";
    }
}

std::string HttpResponse::getContentType(const std::string& extension) {
    if (extension == "html") return "text/html";
    if (extension == "css") return "text/css";
    if (extension == "js") return "application/javascript";
    if (extension == "json") return "application/json";
    if (extension == "png") return "image/png";
    if (extension == "jpg" || extension == "jpeg") return "image/jpeg";
    if (extension == "gif") return "image/gif";
    return "text/plain";
}