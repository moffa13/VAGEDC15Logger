#pragma once

#include <stdexcept>

class ProtocolException : public std::runtime_error {
	using std::runtime_error::runtime_error;
public:
	enum class ExceptionName {
		BAD_CHECKSUM,
		ERROR_RETURNED
	};
	ExceptionName name;
};
