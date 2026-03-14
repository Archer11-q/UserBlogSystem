#ifndef ARTICLEHANDLER_H
#define ARTICLEHANDLER_H

#include "../server/HttpRequest.h"
#include "../server/HttpResponse.h"
#include "../database/ArticleDB.h"
#include <string>

class ArticleHandler {
public:
    static void init();
    
    static void handleCreateArticle(const HttpRequest& req, HttpResponse& res);
    static void handleGetArticle(const HttpRequest& req, HttpResponse& res);
    static void handleGetArticles(const HttpRequest& req, HttpResponse& res);
    static void handleUpdateArticle(const HttpRequest& req, HttpResponse& res);
    static void handleDeleteArticle(const HttpRequest& req, HttpResponse& res);
    static void handleGetUserArticles(const HttpRequest& req, HttpResponse& res);

private:
    static ArticleDB articleDB;
    static bool validateSession(const HttpRequest& req, int& userId);
};

#endif