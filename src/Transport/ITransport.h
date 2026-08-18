#pragma once
#include <cstdint>
#include <cstddef>

enum class Parity { None, Odd, Even, Mark, Space };

class ITransport {

	public:
		virtual ~ITransport() = default;
		virtual bool open() = 0;
		virtual uint32_t read(uint8_t* data, size_t len) = 0;
		virtual uint32_t write(const uint8_t* data, size_t len) = 0;
		virtual void emptyRXBuffer() = 0;
		virtual void setBreak(bool on) = 0;
		virtual void setBaudRate(int baudRate) = 0;
		virtual void setParity(Parity parity) = 0;
		virtual void setDtr(bool on) = 0;
		virtual void setRts(bool on) = 0;

};

