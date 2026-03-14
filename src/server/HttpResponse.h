#ifndef HTTPRESPONSE_H
#define HTTPRESPONSE_H

#include <string>
#include <unordered_map>
#include <sstream>

class HttpResponse {
public:
    enum StatusCode {
        OK = 200,
        BAD_REQUEST = 400,
        UNAUTHORIZED = 401,
        FORBIDDEN = 403,
        NOT_FOUND = 404,
        INTERNAL_SERVER_ERROR = 500
    };

    HttpResponse();
    
    void setStatusCode(StatusCode code);
    void setHeader(const std::string& key, const std::string& value);
    void setBody(const std::string& body);
    void setJsonBody(const std::string& json);
    void setHtmlBody(const std::string& html);
    void setPlainBody(const std::string& text);
    
    std::string toString() const;

private:
    StatusCode statusCode;
    std::unordered_map<std::string, std::string> headers;
    std::string body;
    
    std::string getStatusText() const;
    static std::string getContentType(const std::string& extension);
};

#endif