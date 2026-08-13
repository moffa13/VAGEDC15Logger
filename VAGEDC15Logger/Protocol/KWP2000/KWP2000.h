#pragma once
#include "Protocol/IKWP.h"
#include "KWP2000Message.h"
#include <chrono>

class KWP2000 : public IKWP
{
public:
	KWP2000(std::shared_ptr<ITransport> transport)
		: IKWP(std::move(transport))
	{}
	virtual ~KWP2000();
	void waitP3();
	inline virtual int getBaudRate() const override { return 10400; }
	// KWP2000 on edc15 stops answering between 4500 and 5000 ms
	inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(4000); }
	KWP2000Message readMessage();
	void sendMessage(KWP2000Message& message);
	virtual void disconnect() override;
protected:
	KWP2000Message sendReceive(KWP2000Message& message);
private:
	virtual void onWakeUp(uint16_t version) override;
	int P3{ 25 };
	int P4{ 5 };
};

