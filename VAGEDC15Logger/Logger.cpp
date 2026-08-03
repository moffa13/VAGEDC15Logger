#include "Logger.h"
#include <iostream>

using namespace std;

void Logger::log(const char* message) {

	cout << message << endl;

}

void Logger::log(const std::string& message) {

	cout << message << endl;

}

void Logger::breakLine(int n) {

	if (n <= 0)
		return;

	for (int i{ 0 }; i < n; ++i)
		cout << '\n';

}