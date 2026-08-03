#pragma once

#include <string>

class Logger
{

public:
	static void log(const char* message);

	static void log(const std::string& message);

	static void breakLine(int n);

};

