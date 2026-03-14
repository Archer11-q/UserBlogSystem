#include "Router.h"
#include "../utils/Logger.h"
#include <algorithm>

void Router::addRoute(const std::string& method, const std::string& path, Handler handler) {
    Route route;
    route.method = method;
    route.path = path;
    route.handler = handler;
    
    // 将路径中的参数转换为正则表达式
    std::string regexPath = path;
    std::regex paramRegex(R"(\{([^/]+)\})");
    std::smatch matches;
    std::string::const_iterator searchStart(regexPath.cbegin());
    
    while (std::regex_search(searchStart, regexPath.cend(), matches, paramRegex)) {
        route.paramNames.push_back(matches[1].str());
        regexPath = regexPath.replace(matches.position(0), matches.length(0), "([^/]+)");
        searchStart = regexPath.cbegin() + matches.position(0);
    }
    
    route.pathRegex = std::regex("^" + regexPath + "$");
    routes.push_back(route);
    
    LOG_INFO("Route added: " + method + " " + path);
}

void Router::addGet(const std::string& path, Handler handler) {
    addRoute("GET", path, handler);
}

void Router::addPost(const std::string& path, Handler handler) {
    addRoute("POST", path, handler);
}

void Router::addPut(const std::string& path, Handler handler) {
    addRoute("PUT", path, handler);
}

void Router::addDelete(const std::string& path, Handler handler) {
    addRoute("DELETE", path, handler);
}

bool Router::route(const HttpRequest& request, HttpResponse& response) {
    for (auto& route : routes) {
        std::string methodStr;
        switch (request.getMethod()) {
    	    case HttpRequest::GET: methodStr = "GET"; break;
    	    case HttpRequest::POST: methodStr = "POST"; break;
    	    case HttpRequest::PUT: methodStr = "PUT"; break;
    	    case HttpRequest::DELETE: methodStr = "DELETE"; break;
    	    default: methodStr = "UNKNOWN";
	}
	if (route.method != methodStr) {
            continue;
        }
        
        std::unordered_map<std::string, std::string> params;
        if (matchPath(route.path, request.getPath(), params)) {
            // 创建新的请求对象，包含路径参数
            HttpRequest modifiedRequest = request;
            for (const auto& param : params) {
                modifiedRequest.addHeader("X-Path-Param-" + param.first, param.second);
            }
            
            try {
                route.handler(modifiedRequest, response);
                return true;
            } catch (const std::exception& e) {
                LOG_ERROR(std::string("Handler error: ") + e.what());
                response.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
                response.setJsonBody(R"({"error":"Internal server error"})");
                return true;
            }
        }
    }
    
    if (notFoundHandler) {
        notFoundHandler(request, response);
        return true;
    }
    
    return false;
}

bool Router::matchPath(const std::string& routePath, const std::string& requestPath,
                       std::unordered_map<std::string, std::string>& params) {
    // 先尝试精确匹配
    if (routePath == requestPath) {
        return true;
    }
    
    // 检查是否是参数化路径
    if (routePath.find('{') == std::string::npos) {
        return false;
    }
    
    // 使用正则表达式匹配
    std::string regexPath = routePath;
    std::regex paramRegex(R"(\{([^/]+)\})");
    std::vector<std::string> paramNames;
    
    std::smatch matches;
    std::string::const_iterator searchStart(regexPath.cbegin());
    while (std::regex_search(searchStart, regexPath.cend(), matches, paramRegex)) {
        paramNames.push_back(matches[1].str());
        searchStart = matches.suffix().first;
    }
    
    regexPath = std::regex_replace(routePath, paramRegex, "([^/]+)");
    std::regex pathRegex("^" + regexPath + "$");
    
    std::smatch pathMatches;
    if (std::regex_match(requestPath, pathMatches, pathRegex)) {
        for (size_t i = 0; i < paramNames.size(); ++i) {
            params[paramNames[i]] = pathMatches[i + 1].str();
        }
        return true;
    }
    
    return false;
}

void Router::setNotFoundHandler(Handler handler) {
    notFoundHandler = handler;
}
