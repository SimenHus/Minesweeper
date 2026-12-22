#include "WebServer.hpp"



WebServer::WebServer() {
    crow::mustache::set_global_base(TEMPLATE_DIRECTORY);

    CROW_ROUTE(app, "/")([]() {
        auto page = crow::mustache::load("index.html").render(); return page;
    });


    CROW_WEBSOCKET_ROUTE(app, "/ws")
        .onopen([&](crow::websocket::connection &conn) {
                CROW_LOG_INFO << "new websocket connection";
                std::lock_guard<std::mutex> lock(usersMutex);
                users.insert(&conn);
                })
        .onmessage(
            [this](crow::websocket::connection &conn,
                   const std::string &message,
                   bool isBinary) {
                handleMessage(conn, message, isBinary);
            })
        .onclose([&](crow::websocket::connection &conn, const std::string &reason, uint16_t) {
                CROW_LOG_INFO << "websocket connection closed: " << reason;
                std::lock_guard<std::mutex> lock(usersMutex);
                users.erase(&conn);
                });

}


void WebServer::start() {
    app.port(8000).multithreaded().run();
}

void WebServer::stop() {
    app.stop();
}


void WebServer::broadcast(const std::string &message) {
    std::lock_guard<std::mutex> lock(usersMutex);
    for (auto conn : users) {
        conn->send_text(message);
    }
}


bool WebServer::registerCallback(MessageHandler callback) {
    std::lock_guard<std::mutex> lock(callbackMutex);
    universalCallbacks.push_back(std::move(callback));
    return true;
}

bool WebServer::registerCallback(const std::string &identifier, MessageHandler callback) {
    if (identifier.empty() || !callback) {
        return false;
    }

    std::lock_guard<std::mutex> lock(callbackMutex);
    return callbacks.emplace(identifier, std::move(callback)).second;
}

bool WebServer::unregisterCallback(const std::string &identifier) {
    std::lock_guard<std::mutex> lock(callbackMutex);
    return callbacks.erase(identifier) > 0;
}

void WebServer::handleMessage(crow::websocket::connection &conn, const std::string &message, bool isBinary) {
    if (isBinary) {
        return; // Not correct format
    }

    auto json = crow::json::load(message);

    if (!json || !json.has("type") || !json.has("data")) {
        CROW_LOG_WARNING << "Invalid WebSocket message";
        return; // Not valid message
    }

    if (json["type"].t() != crow::json::type::String) {
        CROW_LOG_WARNING << "Unsupported message format";
        return; // Validate that type is a string. Implement version control here if necessary
    }

    const std::string identifier = json["type"].s();

    MessageHandler callback;
    { // Encapsulate and release mutex in as fast as possible
        std::lock_guard<std::mutex> lock(callbackMutex);

        auto it = callbacks.find(identifier);
        if (it == callbacks.end()) {
            CROW_LOG_WARNING << "Unknown message type: "
                             << identifier;
            return;
        }

        callback = it->second;
        
        try {
            callback(json["data"]);
        } catch (const std::exception& e) {
            CROW_LOG_ERROR << "Message handler failed: "
            << e.what();
        }
    }
}