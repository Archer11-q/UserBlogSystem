#include "HttpRequest.h"
#include <sstream>
#include <cctype>
#include <algorithm>

HttpRequest::HttpRequest() : method(UNKNOWN) {}

bool HttpRequest::parse(const std::string& request) {
    std::istringstream iss(request);
    std::string line;

    // 解析请求行
    if (!std::getline(iss, line)) return false;
    if (!parseRequestLine(line)) return false;

    // 解析头部
    while (std::getline(iss, line) && line != "\r") {
        if (!line.empty() && line != "\r") {
            if (!parseHeader(line)) return false;
        }
    }

    // 解析body
    std::string bodyContent;
    while (std::getline(iss, line)) {
        bodyContent += line + "\n";
    }
    if (!bodyContent.empty()) {
        body = bodyContent.substr(0, bodyContent.length() - 1);
    }

    // 解析参数
    parseParams();

    return true;
}

bool HttpRequest::parseRequestLine(const std::string& line) {
    std::istringstream iss(line);
    std::string methodStr;
    iss >> methodStr >> path >> version;

    // 转换method
    if (methodStr == "GET") method = GET;
    else if (methodStr == "POST") method = POST;
    else if (methodStr == "PUT") method = PUT;
    else if (methodStr == "DELETE") method = DELETE;
    else method = UNKNOWN;

    return method != UNKNOWN;
}

bool HttpRequest::parseHeader(const std::string& line) {
    size_t colonPos = line.find(':');
    if (colonPos == std::string::npos) return false;

    std::string key = line.substr(0, colonPos);
    std::string value = line.substr(colonPos + 1);

    // 去除首尾空格
    key.erase(0, key.find_first_not_of(" \t"));
    key.erase(key.find_last_not_of(" \t") + 1);
    value.erase(0, value.find_first_not_of(" \t"));
    value.erase(value.find_last_not_of(" \t") + 1);

    headers[key] = value;
    return true;
}

void HttpRequest::parseParams() {
    // 解析URL参数
    size_t qPos = path.find('?');
    if (qPos != std::string::npos) {
        std::string queryString = path.substr(qPos + 1);
        path = path.substr(0, qPos);

        std::istringstream iss(queryString);
        std::string pair;
        while (std::getline(iss, pair, '&')) {
            size_t eqPos = pair.find('=');
            if (eqPos != std::string::npos) {
                std::string key = pair.substr(0, eqPos);
                std::string value = pair.substr(eqPos + 1);
                params[urlDecode(key)] = urlDecode(value);
            }
        }
    }

    // 解析POST body中的参数
    if (method == POST && headers["Content-Type"] == "application/x-www-form-urlencoded") {
        std::istringstream iss(body);
        std::string pair;
        while (std::getline(iss, pair, '&')) {
            size_t eqPos = pair.find('=');
            if (eqPos != std::string::npos) {
                std::string key = pair.substr(0, eqPos);
                std::string value = pair.substr(eqPos + 1);
                params[urlDecode(key)] = urlDecode(value);
            }
        }
    }
}

std::string HttpRequest::getHeader(const std::string& key) const {
    auto it = headers.find(key);
    return it != headers.end() ? it->second : "";
}

std::string HttpRequest::getParam(const std::string& key) const {
    auto it = params.find(key);
    return it != params.end() ? it->second : "";
}

void HttpRequest::addHeader(const std::string& key, const std::string& value) {
    headers[key] = value;
}

std::string HttpRequest::urlDecode(const std::string& str) {
    std::string result;
    for (size_t i = 0; i < str.length(); ++i) {
        if (str[i] == '%' && i + 2 < str.length()) {
            int value;
            std::istringstream iss(str.substr(i + 1, 2));
            if (iss >> std::hex >> value) {
                result += static_cast<char>(value);
                i += 2;
            } else {
                result += '%';
            }
        } else if (str[i] == '+') {
            result += ' ';
        } else {
            result += str[i];
        }
    }
    return result;
}