#ifndef ROUTER_H
#define ROUTER_H

#include "HttpRequest.h"
#include "HttpResponse.h"
#include <functional>
#include <unordered_map>
#include <vector>
#include <regex>

class Router {
public:
    using Handler = std::function<void(const HttpRequest&, HttpResponse&)>;
    
    void addRoute(const std::string& method, const std::string& path, Handler handler);
    void addGet(const std::string& path, Handler handler);
    void addPost(const std::string& path, Handler handler);
    void addPut(const std::string& path, Handler handler);
    void addDelete(const std::string& path, Handler handler);
    
    bool route(const HttpRequest& request, HttpResponse& response);
    void setNotFoundHandler(Handler handler);

private:
    struct Route {
        std::string method;
        std::string path;
        std::regex pathRegex;
        std::vector<std::string> paramNames;
        Handler handler;
    };
    
    std::vector<Route> routes;
    Handler notFoundHandler;
    
    bool matchPath(const std::string& routePath, const std::string& requestPath, 
                   std::unordered_map<std::string, std::string>& params);
};

#endif