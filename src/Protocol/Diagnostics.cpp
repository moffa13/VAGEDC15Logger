#include "Diagnostics.h"
#include "Protocol/ECUSession.h"
#include "Protocol/ProtocolException.h"
#include "Protocol/KWP2000/CustomKWP2000.h"
#include "Logging/Logger.h"

#include "Core/Clock.h"

#include <chrono>
#include <memory>
#include <tuple>

template<typename Before, typename After, typename Reconnect>
ThresholdResult Diagnostics::measureThreshold(int lo, int hi, Before&& before, After&& after, Reconnect&& reconnect, int confirmations)
{
    ThresholdResult res{ lo, hi, 0 };

    auto attempt = [&](int waitMs) -> std::pair<bool, int> {
        before();
        const auto t0 = std::chrono::steady_clock::now();
        Clock::wait(waitMs);
        const auto elapsed = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count());
        after();
        return { true, elapsed };
    };

    while (hi - lo > 1) {
        const int mid = lo + (hi - lo) / 2;
        bool ok = false;
        int elapsed = 0;

        // Try multiple times to be sure it fails
        for (int i = 0; i < confirmations; ++i) {
            try {
                std::tie(ok, elapsed) = attempt(mid);
                break;
            }
            catch (const ProtocolException& e) {
                Logger::debug("{} ms: fail {} of {} ({})", mid, i + 1, confirmations, e.what());
                reconnect();
                ok = false;
            }
        }

        if (ok) {
            Logger::debug("{} ms OK (real wait: {} ms)", mid, elapsed);
            lo = mid;
            res.measuredMin = elapsed;
        }
        else {
            Logger::debug("{} ms failed", mid);
            hi = mid;
        }
    }

    res.lastPassed = lo;
    res.firstFailed = hi;
    Logger::info("Threshold between {} and {} ms", lo, hi);
    return res;
}

void Diagnostics::measureSwitchWindow()
{
   
    KWP1281 k1281{ _transport };
    KWP2000 k2000{ _transport };

    auto before = [&]() {
        _transport->setBaudRate(k1281.getBaudRate());
        k1281.connect(0x01);
        k1281.disconnect();
    };

    auto after = [&]() {
        _transport->setBaudRate(k2000.getBaudRate());
        k2000.wakeUp(0x01);
        Clock::wait(k2000.getTimeout());
    };

    auto reconnect = [&]() {
        Clock::wait(k2000.getTimeout());
    };



    measureThreshold(0, 5000, before, after, reconnect, 2);

}

void Diagnostics::measureKWP2000KeepAliveTimeout()
{

    // Create a unique pointer that represents the kwp2000 protocol that implements our custom SID
    auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(_transport);
    CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

    ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(_transport), std::move(customKwp2000Ptr) };

    kwpTransition.connectKWP2000();

    auto action = [&]() {
        customKWP2000.readRam(0xC000, 2);
        };

    auto reconnect = [&]() {
        kwpTransition.connectKWP2000();
        };

    

    measureThreshold(0, 10000, action, action, reconnect, 3);
    

}

void Diagnostics::measureKWP2000Throughput(int samples, int vars)
{

    Logger::info("Testing rate with {} samples of {} vars", samples, vars);

    auto customKwp2000Ptr = std::make_unique<CustomKWP2000>(_transport);
    CustomKWP2000& customKWP2000 = *customKwp2000Ptr;

    ECUSession kwpTransition{ 0x01, std::make_unique<KWP1281>(_transport), std::move(customKwp2000Ptr) };
    
    kwpTransition.connectKWP2000();

    std::vector<uint16_t> variables{};
    variables.reserve(vars);

    for (uint16_t i{ 0 }; i < vars; ++i) {
        variables.push_back(0xC000 + i * 2);
    }

    customKWP2000.prepareLogVariables(variables);
    
    auto now = std::chrono::steady_clock::now();
    for (int i{ 0 }; i < samples; ++i) {
        customKWP2000.customLogRead();
    }
    auto dur = std::chrono::steady_clock::now() - now;
    Logger::info("Time taken: {}", duration_cast<std::chrono::milliseconds>(dur));
    Logger::info("Time for a request: {}", duration_cast<std::chrono::milliseconds>(dur / samples));
    double hz = static_cast<float>(samples) / std::chrono::duration<double>(dur).count();
    Logger::info("Rate: {:.2f} Hz ({:.1f} ms/sample)",
        hz, std::chrono::duration<double, std::milli>(dur / samples).count());

}

