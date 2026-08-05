#pragma once

#include "../IKWP.h"

class KWP2000 : public IKWP
{
public:
	KWP2000(std::shared_ptr<ITransport> transport)
		: IKWP(transport)
	{}
	bool wakeUp(int controllerAddress) override;
private:

};

