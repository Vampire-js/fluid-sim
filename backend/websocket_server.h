#pragma once

#include <websocketpp/config/asio_no_tls.hpp>
#include <websocketpp/server.hpp>

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <set>
#include <thread>
#include <memory>
#include <vector>

class WebSocketServer {
public:
    using server_t = websocketpp::server<websocketpp::config::asio>;
    using connection_hdl = websocketpp::connection_hdl;

    explicit WebSocketServer(uint16_t port = 9002);
    ~WebSocketServer();

    WebSocketServer(const WebSocketServer&) = delete;
    WebSocketServer& operator=(const WebSocketServer&) = delete;

    void start();

    void stop();

    // Broadcast a binary frame to every connected client.
    void broadcast(const void* data, size_t size);

    // Cache a payload that will be sent as a binary frame to every
    // newly connected client (e.g. static wall geometry). Thread-safe.
    void setInitialPayload(std::vector<uint8_t> payload);

private:
    void on_open(connection_hdl hdl);
    void on_close(connection_hdl hdl);

    uint16_t port_;
    server_t server_;
    std::thread thread_;

    std::mutex conn_mutex_;
    std::set<connection_hdl, std::owner_less<connection_hdl>> connections_;

    std::mutex init_mutex_;
    std::vector<uint8_t> initial_payload_;
};
