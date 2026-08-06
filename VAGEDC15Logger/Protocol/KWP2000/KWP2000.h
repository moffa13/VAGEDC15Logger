#pragma once

#include "../IKWP.h"

class KWP2000 : public IKWP
{
public:
	KWP2000(std::shared_ptr<ITransport> transport)
		: IKWP(transport)
	{}
	virtual int getBaudRate() override;
private:
	virtual void onWakeUp(uint16_t version) override;
};

