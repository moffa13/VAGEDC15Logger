#pragma once

#include <string>
#include <iostream>
#include <format>
#include <string_view>

class Logger
{

public:

	template<typename... Args>
	static void log(std::format_string<Args...> format, Args&&... args);

	static void log(const char* message);

	static void log(std::string_view message);

	static void logByte(std::string_view name, uint8_t byte);

	static void breakLine(int n);

};

template<typename ...Args>
inline void Logger::log(std::format_string<Args...> format, Args && ...args)
{

	std::cout << std::format(format, std::forward<Args>(args)...) << std::endl;

}
