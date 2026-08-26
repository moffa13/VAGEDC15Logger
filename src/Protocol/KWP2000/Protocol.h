#pragma once
#include "Protocol/IKWP.h"
#include "Protocol/KWP2000/Message.h"
#include <chrono>

namespace kwp2000 {

	struct TimingParams {
		static constexpr unsigned defaultP3 = 55;
		static constexpr unsigned defaultP4 = 5;
		unsigned P3 = defaultP3;
		unsigned P4 = defaultP4;
	};

	class Protocol : public IKWP
	{
	public:
		Protocol(std::shared_ptr<ITransport> transport, TimingParams timingParams = {})
			: IKWP(std::move(transport)), _timingParams(timingParams)
		{}
		virtual ~Protocol();
		void waitP3();
		inline virtual int getBaudRate() const override { return 10400; }
		// KWP2000 on edc15 stops answering at ~5000ms delay
		inline virtual std::chrono::milliseconds getTimeout() const override { return std::chrono::milliseconds(5200); }
		Message readMessage();
		void sendMessage(Message& message);
		Message sendReceive(Message& message);
		virtual void disconnect() override;
		inline void setTimingParams(TimingParams params) {
			_timingParams = params;
		}
	private:
		virtual void onWakeUp(uint16_t version) override;
		void resync();
		TimingParams _timingParams;
	};

}