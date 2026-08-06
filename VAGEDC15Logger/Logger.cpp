#include "Logger.h"
#include <iostream>
#include <string_view>

using namespace std;

void Logger::log(const char* message) {

	cout << message << endl;

}

void Logger::log(std::string_view message)
{
	cout << message << endl;
}

void Logger::logByte(std::string_view name, uint8_t byte) {
	log("{}: 0x{:02X}", name, byte);
}

void Logger::breakLine(int n) {

	if (n <= 0)
		return;

	for (int i{ 0 }; i < n; ++i)
		cout << '\n';

}