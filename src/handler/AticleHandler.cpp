#include "ArticleHandler.h"
#include "UserHandler.h"
#include "../utils/Logger.h"
#include "../utils/JsonParser.h"
#include <sstream>

ArticleDB ArticleHandler::articleDB;

void ArticleHandler::init() {
    articleDB.init();
    LOG_INFO("ArticleHandler initialized");
}

void ArticleHandler::handleCreateArticle(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }
    
    try {
        JsonValue json = JsonParser::parse(req.getBody());
        auto obj = json.asObject();
        
        std::string title = obj["title"].asString();
        std::string content = obj["content"].asString();
        
        if (title.empty()) {
            res.setStatusCode(HttpResponse::BAD_REQUEST);
            res.setJsonBody(R"({"error":"Title required"})");
            return;
        }
        
        if (articleDB.addArticle(userId, title, content)) {
            JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
                {"success", JsonValue(true)},
                {"message", JsonValue("Article created successfully")}
            });
            res.setJsonBody(JsonParser::stringify(responseObj));
        } else {
            res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
            res.setJsonBody(R"({"error":"Failed to create article"})");
        }
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Create article error: ") + e.what());
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Invalid request format"})");
    }
}

void ArticleHandler::handleGetArticle(const HttpRequest& req, HttpResponse& res) {
    // 从路径参数中获取文章ID
    std::string articleIdStr = req.getHeader("X-Path-Param-id");
    if (articleIdStr.empty()) {
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Article ID required"})");
        return;
    }
    
    int articleId = std::stoi(articleIdStr);
    Article* article = articleDB.getArticleById(articleId);
    
    if (!article) {
        res.setStatusCode(HttpResponse::NOT_FOUND);
        res.setJsonBody(R"({"error":"Article not found"})");
        return;
    }
    
    JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
        {"id", JsonValue(static_cast<double>(article->id))},
        {"userId", JsonValue(static_cast<double>(article->userId))},
        {"author", JsonValue(article->authorName)},
        {"title", JsonValue(article->title)},
        {"content", JsonValue(article->content)},
        {"createdAt", JsonValue(article->createdAt)},
        {"updatedAt", JsonValue(article->updatedAt)}
    });
    
    res.setJsonBody(JsonParser::stringify(responseObj));
    delete article;
}

void ArticleHandler::handleGetArticles(const HttpRequest& req, HttpResponse& res) {
    int limit = 20;
    int offset = 0;
    
    // 从查询参数获取分页信息
    std::string limitStr = req.getParam("limit");
    if (!limitStr.empty()) {
        limit = std::stoi(limitStr);
    }
    
    std::string offsetStr = req.getParam("offset");
    if (!offsetStr.empty()) {
        offset = std::stoi(offsetStr);
    }
    
    auto articles = articleDB.getAllArticles(limit, offset);
    
    std::vector<JsonValue> articlesJson;
    for (const auto& article : articles) {
        articlesJson.push_back(JsonValue(std::unordered_map<std::string, JsonValue>{
            {"id", JsonValue(static_cast<double>(article.id))},
            {"userId", JsonValue(static_cast<double>(article.userId))},
            {"author", JsonValue(article.authorName)},
            {"title", JsonValue(article.title)},
            {"content", JsonValue(article.content.substr(0, 200) + "...")}, // 预览
            {"createdAt", JsonValue(article.createdAt)}
        }));
    }
    
    JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
        {"articles", JsonValue(articlesJson)},
        {"total", JsonValue(static_cast<double>(articles.size()))},
        {"limit", JsonValue(static_cast<double>(limit))},
        {"offset", JsonValue(static_cast<double>(offset))}
    });
    
    res.setJsonBody(JsonParser::stringify(responseObj));
}

void ArticleHandler::handleUpdateArticle(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }

    std::string articleIdStr = req.getHeader("X-Path-Param-id");
    if (articleIdStr.empty()) {
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Article ID required"})");
        return;
    }

    int articleId = std::stoi(articleIdStr);

    // 检查文章是否存在且属于当前用户
    Article* article = articleDB.getArticleById(articleId);
    if (!article) {
        res.setStatusCode(HttpResponse::NOT_FOUND);
        res.setJsonBody(R"({"error":"Article not found"})");
        return;
    }

    if (article->userId != userId) {
        delete article;
        res.setStatusCode(HttpResponse::FORBIDDEN);
        res.setJsonBody(R"({"error":"Permission denied"})");
        return;
    }

    delete article;

    try {
        JsonValue json = JsonParser::parse(req.getBody());
        auto obj = json.asObject();

        std::string title = obj["title"].asString();
        std::string content = obj["content"].asString();

        if (articleDB.updateArticle(articleId, title, content)) {
            res.setJsonBody(R"({"success":true,"message":"Article updated successfully"})");
        } else {
            res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
            res.setJsonBody(R"({"error":"Failed to update article"})");
        }
    } catch (const std::exception& e) {
        LOG_ERROR(std::string("Update article error: ") + e.what());
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Invalid request format"})");
    }
}

void ArticleHandler::handleDeleteArticle(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }

    std::string articleIdStr = req.getHeader("X-Path-Param-id");
    if (articleIdStr.empty()) {
        res.setStatusCode(HttpResponse::BAD_REQUEST);
        res.setJsonBody(R"({"error":"Article ID required"})");
        return;
    }

    int articleId = std::stoi(articleIdStr);

    // 检查文章是否存在且属于当前用户
    Article* article = articleDB.getArticleById(articleId);
    if (!article) {
        res.setStatusCode(HttpResponse::NOT_FOUND);
        res.setJsonBody(R"({"error":"Article not found"})");
        return;
    }

    if (article->userId != userId) {
        delete article;
        res.setStatusCode(HttpResponse::FORBIDDEN);
        res.setJsonBody(R"({"error":"Permission denied"})");
        return;
    }

    delete article;

    if (articleDB.deleteArticle(articleId)) {
        res.setJsonBody(R"({"success":true,"message":"Article deleted successfully"})");
    } else {
        res.setStatusCode(HttpResponse::INTERNAL_SERVER_ERROR);
        res.setJsonBody(R"({"error":"Failed to delete article"})");
    }
}

void ArticleHandler::handleGetUserArticles(const HttpRequest& req, HttpResponse& res) {
    int userId;
    if (!validateSession(req, userId)) {
        res.setStatusCode(HttpResponse::UNAUTHORIZED);
        res.setJsonBody(R"({"error":"Not authenticated"})");
        return;
    }

    int limit = 10;
    int offset = 0;

    std::string limitStr = req.getParam("limit");
    if (!limitStr.empty()) {
        limit = std::stoi(limitStr);
    }

    std::string offsetStr = req.getParam("offset");
    if (!offsetStr.empty()) {
        offset = std::stoi(offsetStr);
    }

    auto articles = articleDB.getArticlesByUser(userId, limit, offset);

    std::vector<JsonValue> articlesJson;
    for (const auto& article : articles) {
        articlesJson.push_back(JsonValue(std::unordered_map<std::string, JsonValue>{
            {"id", JsonValue(static_cast<double>(article.id))},
            {"title", JsonValue(article.title)},
            {"content", JsonValue(article.content.substr(0, 100) + "...")},
            {"createdAt", JsonValue(article.createdAt)}
        }));
    }

    JsonValue responseObj = JsonValue(std::unordered_map<std::string, JsonValue>{
        {"articles", JsonValue(articlesJson)},
        {"total", JsonValue(static_cast<double>(articles.size()))}
    });

    res.setJsonBody(JsonParser::stringify(responseObj));
}

bool ArticleHandler::validateSession(const HttpRequest& req, int& userId) {
    std::string cookie = req.getHeader("Cookie");
    if (cookie.empty()) return false;

    size_t pos = cookie.find("session=");
    if (pos == std::string::npos) return false;

    // 这里应该与UserHandler共享session验证
    // 简单实现，实际应该使用统一的session管理
    pos += 8;
    size_t end = cookie.find(';', pos);
    std::string sessionId = cookie.substr(pos, end - pos);

    // 模拟session验证，实际应该调用UserHandler的验证方法
    // 这里简化为总是返回userId=1
    userId = 1;
    return true;
}