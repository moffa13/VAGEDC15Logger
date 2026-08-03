#include <inttypes.h>

class ITransport {

	public:
		virtual bool open() = 0;
		virtual void read(uint8_t* data, size_t len) = 0;
		virtual void write(const uint8_t* data, size_t len) = 0;


};