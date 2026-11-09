#include "Core/Clock.h"
#include "Diagnostics.h"
#include "Protocol/ECUSession.h"
#include "Protocol/KWP2000/CustomProtocol.h"
#include "Protocol/ProtocolException.h"
#include <vagedc15/Logging/Logger.h>
#include <chrono>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>



Diagnostics::Diagnostics(std::shared_ptr<ITransport> transport) : 
    _transport(std::move(transport)), 
    _oldLogLevel(Logger::level),
    _session{
        0x01,
        std::make_unique<kwp1281::Protocol>(_transport), 
        std::make_unique<kwp2000::CustomProtocol>(_transport)
    }
{

    Logger::level = Logger::Level::None;

}

Diagnostics::~Diagnostics()
{

    Logger::level = _oldLogLevel;

}

void Diagnostics::log(std::string_view s) const {
    Logger::level = Logger::Level::Debug;
    Logger::info(s);
    Logger::level = Logger::Level::None;
}

template<typename Before, typename After, typename Reconnect>
int Diagnostics::measureThreshold(int lo, int hi, int margin, bool findHighest, Before&& before, After&& after, Reconnect&& reconnect, int confirmations)
{

    int result{ 0 };

    auto attempt = [&](int waitMs) {
        before();
        Clock::wait(waitMs);
        after();
    };

    while (hi - lo > margin) {
        const int mid = lo + (hi - lo) / 2;
        bool ok = false;

        // Try multiple times to be sure it fails
        for (int i = 0; i < confirmations; ++i) {
            try {
                attempt(mid);
                ok = true;
                break;
            }
            catch (const ProtocolException& e) {
                log("{} ms: fail {} of {} ({})", mid, i + 1, confirmations, e.what());
                reconnect();
                ok = false;
            }
        }

        if (ok) {
            log("{} ms OK", mid);
            if (findHighest) {
                lo = mid;
            }
            else {
                hi = mid;
            }
            
            result = mid;
        }
        else {
            log("{} ms failed", mid);
            if (findHighest) {
                hi = mid;
            }
            else {
                lo = mid;
            }
        }
    }

    return result;
}

template<typename Action, typename ParamChange, typename Reconnect>
int Diagnostics::measureP(int lo, int hi, int margin, bool findHighest, ParamChange&& paramChange, Action&& func, Reconnect&& reconnect, int confirmations)
{

    int result{ 0 };
    bool ok{ true };
    while (hi - lo > margin) {
        const int mid = lo + (hi - lo) / 2;
        

        // Try multiple times to be sure it fails
        for (int i = 0; i < confirmations; ++i) {
            try {
                paramChange(mid);
                if (!ok)
                    reconnect();
                func();
                ok = true;
                break;
            }
            catch (const ProtocolException& e) {
                log("{} ms: fail {} of {} ({})", mid, i + 1, confirmations, e.what());
                ok = false;
            }
        }

        if (ok) {
            log("{} ms OK", mid);
            if (findHighest) {
                lo = mid;
            }
            else {
                hi = mid;
            }
            result = mid;
        }
        else {
            log("{} ms failed", mid);
            if (findHighest) {
                hi = mid;
            }
            else {
                lo = mid;
            }
        }
    }

    return result;
}

void Diagnostics::measureSwitchWindow()
{

    log("Testing switch window time bounds (min and max) at end of KWP1281 to enter KWP2000...");
   
    kwp1281::Protocol& k1281{ _session.kwp1281() };
    kwp2000::Protocol k2000{ _session.kwp2000() };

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

    int maxThreshold{ 5 };

    log("Testing higher bound");
    int highBoundRes = measureThreshold(0, 3000, maxThreshold, true, before, after, reconnect, 1);
    log("Testing lower bound");
    int lowBoundRes = measureThreshold(0, highBoundRes, maxThreshold, false, before, after, reconnect, 1);

    log("The connect window between KWP1281 and KWP2000 should be roughly between {}ms and {}ms", lowBoundRes, highBoundRes);

}

void Diagnostics::measureKWP1281KeepAliveTimeout()
{

    log("Testing KWP1281 timeout...");


    _session.connectKWP1281();

    auto action = [&]() {
        _session.kwp1281().sendACKBlockKeepAlive();
        };

    auto reconnect = [&]() {
        _session.connectKWP1281();
        };


    int highBoundRes = measureThreshold(0, 10000, 5, true, action, action, reconnect, 1);

    log("The KWP1281 timeout is roughly {}ms", highBoundRes);
}

void Diagnostics::measureKWP2000KeepAliveTimeout()
{

    log("Testing KWP2000 timeout...");

    _session.connectKWP2000();

    auto action = [&]() {
        custom().readRam(0xC000, 2);
    };

    auto reconnect = [&]() {
        _session.connectKWP2000();
    };

    

    auto highBoundRes = measureThreshold(0, 10000, 5, true, action, action, reconnect, 3);
    
    log("The KWP2000 timeout is roughly {}ms", highBoundRes);
}

void Diagnostics::measureKWP2000Throughput(int samples, int vars)
{

    log("Testing KWP2000 rate with {} samples of {} vars", samples, vars);
    
    _session.connectKWP2000();

    std::vector<uint16_t> variables{};
    variables.reserve(vars);

    for (uint16_t i{ 0 }; i < vars; ++i) {
        variables.push_back(0xC000 + i * 2);
    }

    custom().prepareLogVariables(variables);
    
    auto now = std::chrono::steady_clock::now();
    for (int i{ 0 }; i < samples; ++i) {
        custom().customLogRead();
    }
    auto dur = std::chrono::steady_clock::now() - now;
    log("Time taken: {}", duration_cast<std::chrono::milliseconds>(dur));
    log("Time for a request: {}", duration_cast<std::chrono::milliseconds>(dur / samples));
    double hz = static_cast<float>(samples) / std::chrono::duration<double>(dur).count();
    log("Rate: {:.2f} Hz ({:.1f} ms/sample)",
        hz, std::chrono::duration<double, std::milli>(dur / samples).count());

}

int Diagnostics::measureKWP2000P3()
{
    log("Testing KWP2000 p3min (minimum delay to respect between messages)...");

    auto action = [&]() {
        for (int i{ 0 }; i < 10; ++i) {
            custom().readRam(0xC000, 2);
        }
        };

    auto reconnect = [&]() {
        _session.connectKWP2000();
        };

    auto paramChange = [&](int P3) {
        kwp2000::TimingParams p;
        p.P3 = P3;
        _session.kwp2000().setTimingParams(p);
        };


    _session.connectKWP2000();

    int p3min = measureP(0, 100, 1, false, paramChange, action, reconnect, 1);

    log("The KWP2000 P3 min is {}ms", p3min);

    return p3min;
}

int Diagnostics::measureKWP2000P4()

{

    log("Testing KWP2000 p4min (minimum delay to respect between each byte in a message)...");

    std::vector<uint16_t> variables{};
    int vars{20};
    variables.reserve(vars);

    for (uint16_t i{ 0 }; i < vars; ++i) {
        variables.push_back(0xC000 + i * 2);
    }

    auto action = [&]() {
        for (int i{ 0 }; i < 5; ++i) {
            custom().customLogRead();
        }
        };

    auto reconnect = [&]() {
        _session.connectKWP2000();

        // Prepare a command that will output a lot of bytes so P4 is greatly tested
        custom().prepareLogVariables(variables);

        };

    auto paramChange = [&](int P4) {
        kwp2000::TimingParams p;
        p.P4 = P4;
        _session.kwp2000().setTimingParams(p);
        };


    reconnect();

    int p4min = measureP(0, 10, 1, false, paramChange, action, reconnect, 2);

    log("The KWP2000 P4 min is {}ms", p4min);

    return p4min;
}

