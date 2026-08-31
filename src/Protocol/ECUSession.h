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
	ECUSession(uint8_t controllerAddress, std::unique_ptr<kwp1281::Protocol> kwp1281, std::unique_ptr<kwp2000::Protocol> kwp2000);
	ECUSession(uint8_t controllerAddress, std::shared_ptr<ITransport> transport);
	void connectKWP1281();
	void connectKWP2000();
    template<typename Action, typename First, typename Retry, typename StopPredicate>
    void connectKWP2000Safe(Action&& action, First&& first, Retry&& retry, StopPredicate&& stopPredicate, int retryMax);

	kwp1281::Protocol& kwp1281();
	kwp2000::Protocol& kwp2000();

private:
	uint8_t _controllerAddress;
	std::unique_ptr<kwp1281::Protocol> _kwp1281;
	std::unique_ptr<kwp2000::Protocol> _kwp2000;
	

};

template<typename Action, typename First, typename Retry, typename StopPredicate>
inline void ECUSession::connectKWP2000Safe(Action&& action, First&& first, Retry&& retry, StopPredicate&& stopPredicate, int retryMax)
{

    int tryCount{ 0 };
    int retryCount{ 0 };
    bool wasConnected{ false };

    while(retryCount < retryMax + 1 && !stopPredicate()){
        try {
            if (retryCount > 0)
                Logger::info("Trying to reconnect ({}/{})...", retryCount, retryMax);
            connectKWP2000();
            wasConnected = true;
            if (tryCount == 0)
                first();
            retryCount = 0;
            action();
        }
        catch (const ProtocolException&) {
            // only trigger for the first fail
            if (wasConnected && retryCount == 0) {
                retry();
            }
            Logger::warning("Connection failed.");
            // Added if the user restarts the program fast. It will fail all attempts if no wait
            // Wait only for the first retry, if that does not work, it's probably not the problem
            if (!wasConnected && tryCount == 0) {
                Logger::debug("Waiting {} more ms before trying again...", kwp2000().getTimeout().count());
                Clock::threadWait(static_cast<int>(kwp2000().getTimeout().count()));
            }
                
        }
        tryCount++;
        retryCount++;
    }


}