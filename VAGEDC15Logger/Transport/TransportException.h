#pragma once

#include <stdexcept>

class TransportException : public std::runtime_error {
	using std::runtime_error::runtime_error;
};
