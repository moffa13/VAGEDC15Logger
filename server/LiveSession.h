#pragma once

#include <crow.h>

#include "Protocol/KWP2000/CustomProtocol.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>
#include <nlohmann/json.hpp>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

/// <summary>
/// Owns the ECU connection and pushes the live values to the websocket clients
/// All the communication with the ECU happens in its own thread
/// </summary>
class LiveSession {
public:
    // A KWP2000 message holds 63 bytes: SID, sub command, then 2 bytes per address
    static constexpr size_t MAX_ADDRESSES = 30;

    explicit LiveSession(kwp2000::TimingParams timingParams);

    ~LiveSession();

    LiveSession(const LiveSession&) = delete;
    LiveSession& operator=(const LiveSession&) = delete;

    void addClient(crow::websocket::connection& conn);

    void removeClient(crow::websocket::connection& conn);

    // Returns immediately, the progress is reported through the status events
    void connect(const std::string& protocol, const std::string& port);

    // Returns immediately, a "disconnected" status is sent once the port is released
    void disconnect();

    // Replace the list of RAM addresses to read
    void watch(std::set<uint16_t> addresses);

    void shutdown();

private:
    using SteadyClock = std::chrono::steady_clock;

    static std::string makeEvent(std::string_view event, const nlohmann::json& data);

    void broadcast(const std::string& text);

    void setStatus(const nlohmann::json& status);

    void sendFrame(const nlohmann::json& frame);

    std::vector<uint16_t> getWatched();

    // Thread entry point
    void run(const std::string& protocol, const std::string& port);

    void runSession(const std::string& port, nlohmann::json status);

    void readLoop(
        kwp2000::CustomProtocol& customKWP2000,
        SteadyClock::time_point start,
        nlohmann::json& status
    );

    // The ECU closes the session after about 5 seconds without any request
    void keepAlive(kwp2000::CustomProtocol& customKWP2000);

    kwp2000::TimingParams _timingParams;

    std::mutex _threadMutex;
    std::thread _thread;
    std::atomic_bool _stop{ false };
    std::atomic_bool _active{ false };

    // Protects both the clients and the status, so that a new client never misses an update
    std::mutex _clientsMutex;
    std::set<crow::websocket::connection*> _clients;
    nlohmann::json _status;

    std::mutex _watchedMutex;
    std::vector<uint16_t> _watched;
};
