#include "Diagnostics.h"
#include "Protocol/ECUSession.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/KWP2000/CustomKWP2000.h"
#include "Logging/Logger.h"

#include "Clock.h"

#include <chrono>
#include <memory>


void Diagnostics::measureKWP2000KeepAliveTimeout()
{

    KWP2000TimingParams ppp{ 15, 2 };

    // Create a unique pointer that represents the kwp2000 protocol that implements our custom SID
    auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(_transport, ppp);
    CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

    ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(_transport), std::move(customKwp2000Ptr) };

    kwpTransition.connectKWP2000();

    int time0 = 0;
    int time1 = 10000;
    int act = time1/2;
    auto dichotomic = [&](bool worked) {
        if (worked) {
            time0 = act;
            act = act + ((time1 - act) / 2);
        }
        else {
            time1 = act;
            act = act - ((act - time0) / 2);
        }
    };
    while (true) {



        try {
            Logger::debug("Testing {} ms of wait", act);
            // For instance, try to read ram
            customKWP2000.readRam(0xC000, 2);
            Clock::wait(act);
            customKWP2000.readRam(0xC000, 2);
            

            Logger::debug("Passed {} ms", act);
            int temp = act;
            dichotomic(true);
            if (act == temp) {
                Logger::info("Dichotomic search converges at {} ms", act);
                break;
            }

        }
        catch (const ProtocolException& e) {
            Logger::debug("Failed {} ms", act);
            kwpTransition.connectKWP2000();
            Clock::wait(100);
            dichotomic(false);
        }

    }
    

}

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

