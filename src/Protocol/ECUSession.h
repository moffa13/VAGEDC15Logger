#pragma once

#include "Transport/ITransport.h"
#include "Protocol/KWP1281/Protocol.h"
#include "Protocol/KWP2000/Protocol.h"
#include "Protocol/ProtocolException.h"
#include "Core/Clock.h"

#include <memory>

class ECUSession
{

public:

    enum class SessionResult { Stopped, RetriesExhausted };

	ECUSession(uint8_t controllerAddress, std::unique_ptr<kwp1281::Protocol> kwp1281, std::unique_ptr<kwp2000::Protocol> kwp2000);
	ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport);
	void connectKWP1281();
	void connectKWP2000();
    template<typename Action, typename First, typename Retry, typename StopPredicate>
    SessionResult connectKWP2000Safe(Action&& action, First&& first, Retry&& retry, StopPredicate&& stopPredicate, int retryMax);

	kwp1281::Protocol& kwp1281();
	kwp2000::Protocol& kwp2000();

private:
	uint8_t _controllerAddress;
	std::unique_ptr<kwp1281::Protocol> _kwp1281;
	std::unique_ptr<kwp2000::Protocol> _kwp2000;
	

};



template<typename Action, typename First, typename Retry, typename StopPredicate>
inline ECUSession::SessionResult ECUSession::connectKWP2000Safe(Action&& action, First&& first, Retry&& retry, StopPredicate&& stopPredicate, int retryMax)
{
    if (retryMax < 0) retryMax = 0;

    int failures{ 0 };
    bool firstDone{ false };
    bool wasConnected{ false };
    bool finished{ false };
    constexpr int minimumSecondValidSession = 1;

    while (!stopPredicate() && !finished) {

        if (failures > retryMax)
            return SessionResult::RetriesExhausted;

        try {
            if (failures > 0)
                Logger::info("Trying to reconnect ({}/{})...", failures, retryMax);
            connectKWP2000();
        }
        catch (const ProtocolException& e) {
            Logger::warning("Connection failed: {}", e.what());

            // Added if the user restarts the program fast. It will fail all attempts if no wait
            // Wait only for the first retry, if that does not work, it's probably not the problem
            if (!wasConnected && failures == 0) {
                Logger::debug("Waiting {} more ms before trying again...", kwp2000().getTimeout().count());
                Clock::threadWait(static_cast<int>(kwp2000().getTimeout().count()));
            }
            ++failures;
            continue;
        }

        wasConnected = true;
        const auto connectedAt = std::chrono::steady_clock::now();
        bool inAction{ false };

        try {
            if (!firstDone) {
                first();
                firstDone = true;
            }
            if (!stopPredicate()) {
                inAction = true;
                action();
                finished = true;
            }
            failures = 0;
        }
        catch (const ProtocolException& e) {
            Logger::warning("Session lost: {}", e.what());
            if (inAction)
                retry();


            if (std::chrono::steady_clock::now() - connectedAt > std::chrono::seconds{ minimumSecondValidSession })
                failures = 0;
            ++failures;
        }
    }

    return SessionResult::Stopped;
}