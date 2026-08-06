#pragma once

#include "../IKWP.h"

#include <chrono>

class KWP2000 : public IKWP
{
public:
	KWP2000(std::shared_ptr<ITransport> transport)
		: IKWP(transport)
	{}
	inline virtual int getBaudRate() const override { return 10400; }
	inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(1000); }
private:
	virtual void onWakeUp(uint16_t version) override;

};

