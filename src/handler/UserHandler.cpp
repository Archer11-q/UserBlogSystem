#include "UserHandler.h"
#include "../utils/Logger.h"
#include "../utils/JsonParser.h"
#include <random>
#include <sstream>
#include <iomanip>
#include <unordered_map>

UserDB UserHandler::userDB;
static std::unordered_map<std::string, int> sessions; // sessionId -> userId

void UserHandler::init() {
    userDB.init();
    LOG_INFO("UserHandler initialized");
}

void UserHandler::handleRegister(const HttpRequest& req, HttpResponse& res) {
    try {
        // 解析JSON请求体
        JsonValue json = JsonParser::parse(req.getBody());
        auto obj = json.asObject();
        
        std::string username = obj["username"].asString();
        std::string password = obj["password"].asString();
        std::string email = obj.count("email") ? obj["email"].asString() : "";
        
        if (username.empty() || password.empty()) {
            res.setStatusCode(HttpResponse::BAD_REQUEST);
            res.setJsonBody(R"({"error":"Username and password required"})");
            return;
        }
        
        // 检查用户是否已存在
        User* existingUser = userDB.getUserByUsername(username);
        if (existingUser) {
            delete existingUser;
            res.setStatusCode(HttpResponse::BAD_REQUEST);
            res.setJsonBody(R"({"error":"Username already exists"})");
            return;
        }
        
        // 添加用户（实际应用中应该对密码进行哈希处理）
        if (userDB.addUser(username, password, email)) {
            res.setJsonBody(R"({"success":true,"message":"User registered successfully"})");
        } else {
            res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
            res.setJsonBody(R"({"error":"Failed to register user"})");
        }
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Register error: ") + e.what());
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Invalid request format"})");
    }
}

void UserHandler::handleLogin(const HttpRequest& req, HttpResponse& res) {
    try {
        JsonValue json = JsonParser::parse(req.getBody());
        auto obj = json.asObject();
        
        std::string username = obj["username"].asString();
        std::string password = obj["password"].asString();
        
        if (username.empty() || password.empty()) {
            res.setStatusCode(HttpResponse::BAD_REQUEST);
            res.setJsonBody(R"({"error":"Username and password required"})");
            return;
        }
        
        if (userDB.authenticateUser(username, password)) {
            User* user = userDB.getUserByUsername(username);
            if (user) {
                // 创建session
                createSession(user->id, res);
                
                JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
                    {"success", JsonValue(true)},
                    {"message", JsonValue("Login successful")},
                    {"userId", JsonValue(static_cast<double>(user->id))},
                    {"username", JsonValue(user->username)}
                });
                
                res.setJsonBody(JsonParser::stringify(responseObj));
                delete user;
            } else {
                res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
                res.setJsonBody(R"({"error":"User data error"})");
            }
        } else {
            res.setStatusCode(HttpResponse::UNAUTHORIZED);
            res.setJsonBody(R"({"error":"Invalid username or password"})");
        }
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Login error: ") + e.what());
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Invalid request format"})");
    }
}

void UserHandler::handleGetProfile(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }
    
    User* user = userDB.getUserById(userId);
    if (!user) {
        res.setStatusCode(HttpResponse::NOT_FOUND);
        res.setJsonBody(R"({"error":"User not found"})");
        return;
    }
    
    JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
        {"userId", JsonValue(static_cast<double>(user->id))},
        {"username", JsonValue(user->username)},
        {"email", JsonValue(user->email)},
        {"createdAt", JsonValue(user->createdAt)}
    });
    
    res.setJsonBody(JsonParser::stringify(responseObj));
    delete user;
}

void UserHandler::handleUpdateProfile(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }
    
    try {
        JsonValue json = JsonParser::parse(req.getBody());
        auto obj = json.asObject();
        
        std::string email = obj["email"].asString();
        
        if (userDB.updateUser(userId, email)) {
            res.setJsonBody(R"({"success":true,"message":"Profile updated successfully"})");
        } else {
            res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
            res.setJsonBody(R"({"error":"Failed to update profile"})");
        }
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Update profile error: ") + e.what());
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Invalid request format"})");
    }
}

void UserHandler::handleLogout(const HttpRequest& req, HttpResponse& res) {
    std::string sessionId = req.getHeader("Cookie");
    if (!sessionId.empty()) {
        size_t pos = sessionId.find("session=");
        if (pos != std::string::npos) {
            pos += 8;
            size_t end = sessionId.find(';', pos);
            sessionId = sessionId.substr(pos, end - pos);
            sessions.erase(sessionId);
        }
    }
    
    res.setJsonBody(R"({"success":true,"message":"Logged out successfully"})");
}

std::string UserHandler::generateSessionId() {
    static const char* chars = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dis(0, 61);
    
    std::string sessionId;
    for (int i = 0; i < 32; ++i) {
        sessionId += chars[dis(gen)];
    }
    return sessionId;
}

bool UserHandler::validateSession(const HttpRequest& req, int& userId) {
    std::string cookie = req.getHeader("Cookie");
    if (cookie.empty()) return false;
    
    size_t pos = cookie.find("session=");
    if (pos == std::string::npos) return false;
    
    pos += 8;
    size_t end = cookie.find(';', pos);
    std::string sessionId = cookie.substr(pos, end - pos);
    
    auto it = sessions.find(sessionId);
    if (it == sessions.end()) return false;
    
    userId = it->second;
    return true;
}

void UserHandler::createSession(int userId, HttpResponse& res) {
    std::string sessionId = generateSessionId();
    sessions[sessionId] = userId;
    res.setHeader("Set-Cookie", "session=" + sessionId + "; HttpOnly; Path=/");
}