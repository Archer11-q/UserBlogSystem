#ifndef USERHANDLER_H
#define USERHANDLER_H

#include "../server/HttpRequest.h"
#include "../server/HttpResponse.h"
#include "../database/UserDB.h"
#include <string>

class UserHandler {
public:
    static void init();
    
    static void handleRegister(const HttpRequest& req, HttpResponse& res);
    static void handleLogin(const HttpRequest& req, HttpResponse& res);
    static void handleGetProfile(const HttpRequest& req, HttpResponse& res);
    static void handleUpdateProfile(const HttpRequest& req, HttpResponse& res);
    static void handleLogout(const HttpRequest& req, HttpResponse& res);

private:
    static UserDB userDB;
    static std::string generateSessionId();
    static bool validateSession(const HttpRequest& req, int& userId);
    static void createSession(int userId, HttpResponse& res);
};

#endif