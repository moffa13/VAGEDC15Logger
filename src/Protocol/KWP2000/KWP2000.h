#pragma once
#include "Protocol/IKWP.h"
#include "KWP2000Message.h"
#include <chrono>

struct KWP2000TimingParams {
	static constexpr unsigned defaultP3 = 55;
	static constexpr unsigned defaultP4 = 5;
	unsigned P3 = defaultP3;
	unsigned P4 = defaultP4;
};

class KWP2000 : public IKWP
{
public:
	KWP2000(std::shared_ptr<ITransport> transport, KWP2000TimingParams timingParams = {})
		: IKWP(std::move(transport)), _timingParams(timingParams)
	{}
	virtual ~KWP2000();
	void waitP3();
	inline virtual int getBaudRate() const override { return 10400; }
	// KWP2000 on edc15 stops answering at ~5000ms delay
	inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(5200); }
	KWP2000Message readMessage();
	void sendMessage(KWP2000Message& message);
	KWP2000Message sendReceive(KWP2000Message& message);
	virtual void disconnect() override;
	inline void setTimingParams(KWP2000TimingParams params) {
		_timingParams = params;
	}
private:
	virtual void onWakeUp(uint16_t version) override;
	void resync();
	KWP2000TimingParams _timingParams;
};

