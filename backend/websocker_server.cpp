#include "websocket_server.h"

#include <iostream>

WebSocketServer::WebSocketServer(uint16_t port) : port_(port) {
    server_.clear_access_channels(websocketpp::log::alevel::all);
    server_.clear_error_channels(websocketpp::log::elevel::all);

    server_.init_asio();
    server_.set_reuse_addr(true);

    server_.set_open_handler(
        [this](connection_hdl hdl) { on_open(hdl); });
    server_.set_close_handler(
        [this](connection_hdl hdl) { on_close(hdl); });
}

WebSocketServer::~WebSocketServer() {
    stop();
}

void WebSocketServer::start() {
    server_.listen(port_);
    server_.start_accept();

    thread_ = std::thread([this]() {
        try {
            server_.run();
        } catch (const std::exception& e) {
            std::cerr << "WebSocket server error: " << e.what() << "\n";
        }
    });

    std::cout << "WebSocket server listening on ws://localhost:"
              << port_ << "\n";
}

void WebSocketServer::stop() {
    if (!thread_.joinable()) return;

    server_.stop_listening();
    {
        std::lock_guard<std::mutex> lock(conn_mutex_);
        for (auto& hdl : connections_) {
            websocketpp::lib::error_code ec;
            server_.close(hdl, websocketpp::close::status::going_away,
                          "server shutdown", ec);
        }
        connections_.clear();
    }
    server_.stop();
    thread_.join();
}

void WebSocketServer::broadcast(const void* data, size_t size) {
    std::lock_guard<std::mutex> lock(conn_mutex_);
    for (auto it = connections_.begin(); it != connections_.end(); ) {
        websocketpp::lib::error_code ec;
        server_.send(*it, data, size,
                     websocketpp::frame::opcode::binary, ec);
        if (ec) {
            it = connections_.erase(it);
        } else {
            ++it;
        }
    }
}

void WebSocketServer::setInitialPayload(std::vector<uint8_t> payload) {
    std::lock_guard<std::mutex> lock(init_mutex_);
    initial_payload_ = std::move(payload);
}

void WebSocketServer::on_open(connection_hdl hdl) {
    {
        std::lock_guard<std::mutex> lock(conn_mutex_);
        connections_.insert(hdl);
    }

    std::vector<uint8_t> payload;
    {
        std::lock_guard<std::mutex> lock(init_mutex_);
        payload = initial_payload_;
    }
    if (!payload.empty()) {
        websocketpp::lib::error_code ec;
        server_.send(hdl, payload.data(), payload.size(),
                     websocketpp::frame::opcode::binary, ec);
    }
}

void WebSocketServer::on_close(connection_hdl hdl) {
    std::lock_guard<std::mutex> lock(conn_mutex_);
    connections_.erase(hdl);
}
