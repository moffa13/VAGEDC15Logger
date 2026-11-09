#pragma once
#include "Transport/ITransport.h"
#include <vagedc15/Logging/Logger.h>
#include "Protocol/KWP2000/CustomProtocol.h"
#include "Protocol/ECUSession.h"
#include <memory>
#include <format>

class Diagnostics {
public:
    Diagnostics(std::shared_ptr<ITransport> transport);
    ~Diagnostics();
    void measureKWP1281KeepAliveTimeout();
    void measureKWP2000KeepAliveTimeout();
    void measureSwitchWindow();
    void measureKWP2000Throughput(int samples, int vars);
    int measureKWP2000P3();
    int measureKWP2000P4();  

private:
    template<typename Before, typename After, typename Reconnect>
    int measureThreshold(int lo, int hi, int margin, bool findHighest, Before&& before, After&& after, Reconnect&& reconnect, int confirmations);
    template<typename Action, typename ParamChange, typename Reconnect>
    int measureP(int lo, int hi, int margin, bool findHighest, ParamChange&& paramChange, Action&& func, Reconnect&& reconnect, int confirmations);
    template<typename ...Args>
    void log(std::format_string<Args...> format, Args&&... args) const;
    void log(std::string_view s) const;
    ECUSession& session() { return _session; }
    kwp2000::CustomProtocol& custom() { return static_cast<kwp2000::CustomProtocol&>(_session.kwp2000()); }
    std::shared_ptr<ITransport> _transport;
    Logger::Level _oldLogLevel;
    ECUSession _session;
};

template<typename ...Args>
void Diagnostics::log(std::format_string<Args...> format, Args&&... args) const {
    Logger::level = Logger::Level::Debug;
    Logger::info(format, std::forward<Args>(args)...);
    Logger::level = Logger::Level::None;
}
