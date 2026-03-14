#ifndef HTTPREQUEST_H
#define HTTPREQUEST_H

#include <string>
#include <unordered_map>
#include <vector>

class HttpRequest {
public:
    enum Method { GET, POST, PUT, DELETE, UNKNOWN };

    HttpRequest();

    bool parse(const std::string& request);

    Method getMethod() const { return method; }
    std::string getPath() const { return path; }
    std::string getVersion() const { return version; }
    std::string getHeader(const std::string& key) const;
    std::string getParam(const std::string& key) const;
    std::string getBody() const { return body; }

    void setPath(const std::string& p) { path = p; }
    void setMethod(Method m) { method = m; }
    void addHeader(const std::string& key, const std::string& value);
    void setBody(const std::string& b) { body = b; }

private:
    Method method;
    std::string path;
    std::string version;
    std::unordered_map<std::string, std::string> headers;
    std::unordered_map<std::string, std::string> params;
    std::string body;

    bool parseRequestLine(const std::string& line);
    bool parseHeader(const std::string& line);
    void parseParams();
    std::string urlDecode(const std::string& str);
};

#endif