#include "Diagnostics.h"
#include "Protocol/ECUSession.h"
#include "Logging/Logger.h"

#include <chrono>

void Diagnostics::measureKWP2000Throughput(int samples)
{

    ECUSession kwpTransition{ 0x01, _transport };

    kwpTransition.connectKWP2000();
    KWP2000Message send;
    KWP2000Message recv;
    send.format = 0x80;
    send.sid = 0x28;
    send.data = { 0x01, 0xC0, 0xC2, 0xC8, 0x20, 0xC8, 0x24, 0xC8, 0x26, 0xC8, 0x28, 0xC8, 0x2A, 0xC8, 0x2C, 0xC8, 0x2E, 0xC8, 0x30, 0xC8, 0x32 };
    kwpTransition.kwp2000().sendMessage(send);
    recv = kwpTransition.kwp2000().readMessage();
    Logger::print(recv.toString());
    send.data = { 0x02 };

    auto now = std::chrono::steady_clock::now();
    for (int i{ 0 }; i < samples; ++i) {
        kwpTransition.kwp2000().sendMessage(send);
        recv = kwpTransition.kwp2000().readMessage();
        Logger::print(recv.toString());
    }
    auto dur = std::chrono::steady_clock::now() - now;
    Logger::info("Time taken: {}", duration_cast<std::chrono::milliseconds>(dur));
    Logger::info("Time for a request: {}", duration_cast<std::chrono::milliseconds>(dur / samples));
    double hz = static_cast<float>(samples) / std::chrono::duration<double>(dur).count();
    Logger::info("Rate: {:.2f} Hz ({:.1f} ms/sample)",
        hz, std::chrono::duration<double, std::milli>(dur / samples).count());

}

