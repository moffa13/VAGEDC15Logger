#include "RequestHandler.h"
#include "LiveSession.h"
#include "MapService.h"

// Keep the FTDI header after Crow, it includes windows.h
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "Transport/FTDITransport.h"

#include <nlohmann/json.hpp>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

    // Convert any nlohmann-serializable type to a Crow JSON value
    template <typename T>
    crow::json::wvalue toCrow(const T& value)
    {
        const nlohmann::json json = value;

        return crow::json::wvalue(crow::json::load(json.dump()));
    }

    std::set<uint16_t> parseAddresses(const crow::json::rvalue& list)
    {
        std::set<uint16_t> addresses;

        for (const auto& address : list) {
            const uint64_t value = address.u();

            if (value > 0xFFFF) {
                throw std::runtime_error("RAM addresses must fit in 16 bits");
            }

            addresses.insert(static_cast<uint16_t>(value));
        }

        return addresses;
    }
}

crow::json::wvalue handleRequest(const crow::json::rvalue& req, LiveSession& live)
{
    const std::string method = req["method"].s();

    crow::json::wvalue res;
    res["id"] = req["id"].i();

    try {
        if (method == "listPorts") {
            res["result"] = FTDITransport::devices();
        }
        else if (method == "listMaps") {
            res["result"] = toCrow(MapService::listMaps());
        }
        else if (method == "getMap") {
            res["result"] = toCrow(MapService::getMap(req["params"]["id"].s()));
        }
        else if (method == "listChannels") {
            // The live pointer only needs the frames, not this list
            res["result"] = toCrow(std::vector<std::string>{});
        }
        else if (method == "connect") {
            const auto& params = req["params"];
            live.connect(params["protocol"].s(), params["port"].s());
            res["result"] = nullptr;
        }
        else if (method == "disconnect") {
            live.disconnect();
            res["result"] = nullptr;
        }
        else if (method == "watch") {
            live.watch(parseAddresses(req["params"]["addresses"]));
            res["result"] = nullptr;
        }
        else {
            res["error"] = "Unknown method: " + method;
        }
    }
    catch (const std::exception& e) {
        res["error"] = std::string(e.what());
    }

    return res;
}
