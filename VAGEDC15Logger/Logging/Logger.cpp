#include "Logger.h"
#include <iostream>
#include <string_view>

using namespace std;

void Logger::print(std::string_view message)
{
	std::cout << message << '\n';
}


void Logger::logByte(std::string_view name, uint8_t byte) {
	trace("{}: 0x{:02X}", name, byte);
}

void Logger::logByte(uint8_t byte) {
	trace("Byte value: 0x{:02X}", byte);
}

void Logger::logUInt16(uint16_t w) {
	trace("Word value: 0x{:04X}", w);
}

void Logger::breakLine(int n) {

	if (n <= 0)
		return;

	for (int i{ 0 }; i < n; ++i)
		cout << '\n';

}

void Logger::logLevel(Level l, std::string_view message)
{
	if (l < level) {
		return;
	}

	std::cout << prefix(l) << message << '\n';
}

void Logger::trace(std::string_view message) { logLevel(Level::Trace, message); }
void Logger::debug(std::string_view message) { logLevel(Level::Debug, message); }
void Logger::info(std::string_view message) { logLevel(Level::Info, message); }
void Logger::warning(std::string_view message) { logLevel(Level::Warning, message); }
void Logger::error(std::string_view message) { logLevel(Level::Error, message); }

void Logger::overlay(std::string_view message)
{
	static size_t lastLength = 0;

	std::cout << '\r' << message;
	if (message.size() < lastLength)
		std::cout << std::string(lastLength - message.size(), ' ')
		<< std::string(lastLength - message.size(), '\b');
	std::cout << std::flush;

	lastLength = message.size();
}