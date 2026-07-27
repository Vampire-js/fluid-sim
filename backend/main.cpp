#include <chrono>
#include <cstdint>
#include <cstring>
#include <thread>
#include <vector>

#include "simulation.h"
#include "websocket_server.h"

// Simple binary protocol:
//   byte 0 = message type
//     0x01 -> particles (repeating float32 x, y, vx, vy)
//     0x02 -> walls     (repeating float32 x, y, w, h)
//   bytes 1..N = payload
constexpr uint8_t MSG_PARTICLES = 0x01;
constexpr uint8_t MSG_WALLS     = 0x02;

template <typename T>
static std::vector<uint8_t> buildMessage(uint8_t type,
                                         const std::vector<T>& items) {
    std::vector<uint8_t> buf(1 + items.size() * sizeof(T));
    buf[0] = type;
    if (!items.empty()) {
        std::memcpy(buf.data() + 1, items.data(), items.size() * sizeof(T));
    }
    return buf;
}

int main() {
    Simulation sim;
    WebSocketServer server(9002);

    // Walls are static → cache once so every new client receives them
    // immediately on connect.
    server.setInitialPayload(buildMessage(MSG_WALLS, sim.walls));

    server.start();

    const auto frame = std::chrono::milliseconds(16); // ~60 fps
    std::vector<uint8_t> particleBuf;

    while (true) {
        sim.update(1.0f / 60.0f);

        particleBuf = buildMessage(MSG_PARTICLES, sim.particles);
        server.broadcast(particleBuf.data(), particleBuf.size());

        std::this_thread::sleep_for(frame);
    }
    return 0;
}
