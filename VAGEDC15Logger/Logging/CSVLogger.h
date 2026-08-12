#pragma once
#include "MeasurementCatalog.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include <chrono>
#include "Utilities.h"


class CSVLogger
{
public:
	CSVLogger(const std::filesystem::path& path, std::string_view separator = ",");
	void write(std::string_view str);
	void writeUnits(const std::vector<const Measurement*>& measurements);
	void warnConnectionLost();
	template<typename Container>
	inline void writeNames(const Container& elements);
	template<typename Container>
	inline void writeElements(const Container& elements);
private:
	std::string getTimestamp() const;
	std::string _sep;
	std::ofstream _file;
	std::chrono::steady_clock::time_point _start;
	bool _wroteNames{ false };
	bool _wroteUnits{ false };
	size_t _totalSize{ 0 };
};

// Write the names of what is being logged
template<typename Container>
inline void CSVLogger::writeNames(const Container& elements) {

	write(std::format("{}{}{}", "TIME", _sep, Utilities::toString(elements, _sep)));
	_wroteNames = true;
	_totalSize = elements.size();
}

// Write the values (the difference is that the timestamp is added)
template<typename Container>
inline void CSVLogger::writeElements(const Container& elements) {
	if (!_wroteUnits) {
		throw std::logic_error{ "Names and units should be written before the elements in the log file" };
	}
	if (_totalSize != elements.size()) {
		throw std::logic_error{ "The number of elements should be the same as the number of names" };
	}
	write(std::format("{}{}{}", getTimestamp(), _sep, Utilities::toString(elements, _sep)));
}
