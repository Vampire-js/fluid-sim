#include <chrono>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

#include "simulation.h"
#include "websocket_server.h"

using clk = std::chrono::steady_clock;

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

    server.setInitialPayload(buildMessage(MSG_WALLS, sim.walls));
    server.start();

    const auto frame = std::chrono::milliseconds(16); // ~60 fps target
    std::vector<uint8_t> particleBuf;

    auto prev           = clk::now();
    auto lastStatsPrint = prev;

    int    stepsThisSec = 0;
    double physicsMsSum = 0.0;
    double dtSum        = 0.0;

    while (true) {
        auto now = clk::now();
        float dt = std::chrono::duration<float>(now - prev).count();
        prev = now;

        // Clamp huge gaps (first frame, debugger pause, etc.) so a big
        // dt doesn't send particles across the world in one step.
        // if (dt > 0.05f) dt = 0.05f;

        auto t0 = clk::now();
        sim.update(dt);
        physicsMsSum += std::chrono::duration<double, std::milli>(
                            clk::now() - t0).count();
        dtSum += dt;
        ++stepsThisSec;

        particleBuf = buildMessage(MSG_PARTICLES, sim.particles);
        server.broadcast(particleBuf.data(), particleBuf.size());

        // --- Diagnostics once per second. ---
        if (now - lastStatsPrint >= std::chrono::seconds(1)) {
            double avgMs = stepsThisSec > 0 ? physicsMsSum / stepsThisSec : 0.0;
            double avgDt = stepsThisSec > 0 ? (dtSum / stepsThisSec) * 1000.0 : 0.0;
            std::cout << "physics: " << stepsThisSec << " steps/s"
                      << "  avg " << avgMs   << " ms/step"
                      << "  avg dt " << avgDt << " ms"
                      << "  particles=" << sim.particles.size() << "\n";
            stepsThisSec = 0;
            physicsMsSum = 0.0;
            dtSum        = 0.0;
            lastStatsPrint = now;
        }

        std::this_thread::sleep_for(frame);
    }
    return 0;
}


