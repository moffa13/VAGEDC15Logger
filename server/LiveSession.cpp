#include "LiveSession.h"
#include "Identifiers.h"
#include "MapService.h"

// Keep the FTDI header after Crow, it includes windows.h
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Protocol/ECUSession.h"
#include "Protocol/KWP1281/Protocol.h"
#include "Protocol/ProtocolException.h"
#include "Transport/FTDITransport.h"

#include <format>
#include <memory>
#include <stdexcept>
#include <vagedc15/EDC15/EDC15File.h>
#include <vagedc15/Logging/Logger.h>

namespace {

    bool checkIfECUSupportsCustomHandler(kwp2000::CustomProtocol& customKWP2000) {
        try {
            customKWP2000.readRam(0x0000, 2);
        }
        catch (const ProtocolException& e) {
            if (e.name == ProtocolException::ExceptionName::ERROR_RETURNED) {
                return false;
            }
            throw;
        }
        return true;
    }
}

LiveSession::LiveSession(kwp2000::TimingParams timingParams)
    : _timingParams(timingParams)
{
    _status["state"] = "disconnected";
}

LiveSession::~LiveSession()
{
    shutdown();
}

void LiveSession::addClient(crow::websocket::connection& conn)
{
    std::lock_guard lock(_clientsMutex);
    _clients.insert(&conn);
    conn.send_text(makeEvent("status", _status));
}

void LiveSession::removeClient(crow::websocket::connection& conn)
{
    bool noClientLeft = false;

    {
        std::lock_guard lock(_clientsMutex);
        _clients.erase(&conn);
        noClientLeft = _clients.empty();
    }

    // Nobody is looking at the values anymore
    if (noClientLeft) {
        watch({});
    }
}

void LiveSession::connect(const std::string& protocol, const std::string& port)
{
    if (protocol != "KWP2000") {
        throw std::runtime_error("Live values are only available with KWP2000");
    }

    if (port.empty()) {
        throw std::runtime_error("No port selected");
    }

    std::lock_guard lock(_threadMutex);

    if (_active) {
        throw std::runtime_error("A session is already running or still closing");
    }

    // The previous session is over, only its thread remains to be joined
    if (_thread.joinable()) {
        _thread.join();
    }

    _stop = false;
    _active = true;
    _thread = std::thread(&LiveSession::run, this, protocol, port);
}

void LiveSession::disconnect()
{
    _stop = true;
}

void LiveSession::watch(std::set<uint16_t> addresses)
{
    // 0 means that the address was not found
    addresses.erase(0);

    if (addresses.size() > MAX_ADDRESSES) {
        throw std::runtime_error(
            std::format("At most {} addresses can be read at once", MAX_ADDRESSES)
        );
    }

    std::string list;

    for (const uint16_t address : addresses) {
        if (!list.empty()) {
            list += ", ";
        }

        list += toHex(address, 4);
    }

    Logger::debug("Watching {} RAM addresses: [{}]", addresses.size(), list);

    std::lock_guard lock(_watchedMutex);
    _watched.assign(addresses.begin(), addresses.end());
}

void LiveSession::shutdown()
{
    _stop = true;

    {
        std::lock_guard lock(_clientsMutex);
        _clients.clear();
    }

    std::lock_guard lock(_threadMutex);

    if (_thread.joinable()) {
        _thread.join();
    }
}

std::string LiveSession::makeEvent(std::string_view event, const nlohmann::json& data)
{
    nlohmann::json message;
    message["event"] = event;
    message["data"] = data;

    // The ECU identification may contain bytes that are not valid UTF-8
    return message.dump(
        -1, ' ', false,
        nlohmann::json::error_handler_t::replace
    );
}

void LiveSession::broadcast(const std::string& text)
{
    for (crow::websocket::connection* client : _clients) {
        client->send_text(text);
    }
}

void LiveSession::setStatus(const nlohmann::json& status)
{
    std::lock_guard lock(_clientsMutex);
    _status = status;
    broadcast(makeEvent("status", _status));
}

void LiveSession::sendFrame(const nlohmann::json& frame)
{
    std::lock_guard lock(_clientsMutex);
    broadcast(makeEvent("frame", frame));
}

std::vector<uint16_t> LiveSession::getWatched()
{
    std::lock_guard lock(_watchedMutex);

    return _watched;
}

void LiveSession::run(const std::string& protocol, const std::string& port)
{
    nlohmann::json status;
    status["protocol"] = protocol;
    status["port"] = port;

    nlohmann::json finalStatus;
    finalStatus["state"] = "disconnected";

    try {
        runSession(port, status);
    }
    catch (const std::exception& e) {
        Logger::error("Live session stopped: {}", e.what());
        finalStatus = status;
        finalStatus["state"] = "error";
        finalStatus["error"] = e.what();
    }

    // The port is released here, a new session can start
    _active = false;
    setStatus(finalStatus);
}

void LiveSession::runSession(const std::string& port, nlohmann::json status)
{
    constexpr int maxRetry = 5;

    status["state"] = "connecting";
    setStatus(status);

    auto ftdi = std::make_shared<FTDITransport>(port, 9600);
    ftdi->open();

    ECUSession session{
        0x01,
        std::make_unique<kwp1281::Protocol>(ftdi),
        std::make_unique<kwp2000::CustomProtocol>(ftdi, _timingParams)
    };
    auto& customKWP2000 = static_cast<kwp2000::CustomProtocol&>(session.kwp2000());

    const auto start = SteadyClock::now();

    auto first = [&]() {
        if (!checkIfECUSupportsCustomHandler(customKWP2000)) {
            throw std::runtime_error(
                "The ECU has not been flashed with a binary that supports fast logging"
            );
        }

        const std::string_view ecuID = session.kwp1281().getStoredEcuID();
        const std::string_view partNumber = EDC15File::getVAGPartnumber(ecuID);
        status["ecu"]["partNumber"] = partNumber;
        status["ecu"]["softwareVersion"] = "";
        status["ecu"]["description"] = ecuID;

        // The RAM addresses come from the file, so it has to match the ECU
        const std::string_view filePartNumber = MapService::getPartNumber();
        if (partNumber != filePartNumber) {
            Logger::warning(
                "The ECU is a {} but the maps come from a {}, live values may be wrong",
                partNumber, filePartNumber
            );
        }
    };

    auto action = [&]() {
        status["state"] = "connected";
        setStatus(status);
        readLoop(customKWP2000, start, status);
    };

    auto retry = [&]() {
        status["state"] = "connecting";
        status.erase("sampleRate");
        setStatus(status);
    };

    auto stopPredicate = [&]() -> bool {
        return _stop;
    };

    const auto result = session.connectKWP2000Safe(
        action, first, retry, stopPredicate, maxRetry
    );

    if (result != ECUSession::SessionResult::Stopped) {
        throw std::runtime_error("Could not connect to the ECU");
    }
}

void LiveSession::readLoop(
    kwp2000::CustomProtocol& customKWP2000,
    SteadyClock::time_point start,
    nlohmann::json& status
)
{
    // The ECU forgets the list when the session is lost, so always start from scratch
    std::vector<uint16_t> prepared;
    auto rateStart = SteadyClock::now();
    int rateSamples = 0;

    while (!_stop) {
        const std::vector<uint16_t> watched = getWatched();

        if (watched.empty()) {
            keepAlive(customKWP2000);
            prepared.clear();
            rateStart = SteadyClock::now();
            rateSamples = 0;
            continue;
        }

        if (watched != prepared) {
            customKWP2000.prepareLogVariables(watched);
            prepared = watched;
        }

        // The values come back in the same order as the prepared addresses
        const std::vector<uint16_t> raw = customKWP2000.customLogRead();
        const auto now = SteadyClock::now();
        const std::chrono::duration<double, std::milli> elapsed = now - start;

        nlohmann::json frame;
        frame["t"] = elapsed.count();

        for (size_t i = 0; i < raw.size(); ++i) {
            // Same signed raw format as the axis values
            frame["values"][makeChannelId(prepared[i])] = static_cast<int16_t>(raw[i]);
        }

        sendFrame(frame);
        ++rateSamples;

        // Refresh the sample rate once per second
        const std::chrono::duration<double> rateElapsed = now - rateStart;
        if (rateElapsed.count() >= 1.0) {
            status["sampleRate"] = rateSamples / rateElapsed.count();
            setStatus(status);
            rateStart = now;
            rateSamples = 0;
        }
    }
}

void LiveSession::keepAlive(kwp2000::CustomProtocol& customKWP2000)
{
    constexpr auto period = std::chrono::seconds(1);

    if (SteadyClock::now() - customKWP2000.getLastActivity() > period) {
        customKWP2000.readRam(0x0000, 2);
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(20));
}
