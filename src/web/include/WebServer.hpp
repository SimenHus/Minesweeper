#pragma once
#include "crow.h"
#include <mutex>
#include <string>
#include <functional>
#include <unordered_set>
#include <unordered_map>
#include <vector>

class WebServer {

private:
using MessageHandler = std::function<void(const crow::json::rvalue&)>;
    crow::SimpleApp app;

    std::mutex usersMutex;
    std::unordered_set<crow::websocket::connection*> users;

    std::mutex callbackMutex;
    std::unordered_map<std::string, MessageHandler> callbacks;
    std::vector<MessageHandler> universalCallbacks;

    void handleMessage(crow::websocket::connection &conn, const std::string &message, bool isBinary);

public:

    WebServer();

    void start();
    void stop();
    void broadcast(const std::string &message);

    bool registerCallback(MessageHandler callback);
    bool registerCallback(const std::string &identifier, MessageHandler callback);
    bool unregisterCallback(const std::string &identifier);
};
