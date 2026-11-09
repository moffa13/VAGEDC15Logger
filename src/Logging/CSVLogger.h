#pragma once
#include "EDC15/MeasurementCatalog.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <vagedc15/Core/Utilities.h>
#include <vector>

class CSVLogger
{
public:
	CSVLogger(const std::filesystem::path& path, char separator, bool markerSupport = false);
	void writeUnits(const std::vector<const Measurement*>& measurements);
	void warnConnectionLost();
	void deriveNewFilename();
	void addPendingMarker();
	template<typename Container>
	inline void writeNames(const Container& elements, const std::vector<const Measurement*>& oriMeasurements);
	template<typename Container>
	inline void writeElements(const Container& elements);
	inline bool hasDerivedFilename() const {
		return _hasDerivedFilename;
	}
	inline bool fileAlreadyExists() const {
		return _fileAlreadyExists;
	}
	static constexpr char default_separator = ',';
private:
	inline size_t countAutoAddedColumns() {
		if (_markerSupport) return 2;
		return 1;
	}
	void write(std::string_view str);
	void warnMessage(std::string message);
	std::string getTimestamp() const;
	void setHeaderFromFile();
	char _sep;
	std::fstream _file;
	std::chrono::steady_clock::time_point _start;
	std::vector<std::string> _names;
	bool _wroteNames{ false };
	bool _wroteUnits{ false };
	bool _hasDerivedFilename{ false };
	bool _fileAlreadyExists{ false };
	std::string _path;
	bool _markerSupport{ false };
	bool _markerPending{ false };
	size_t _markerN{ 0 };
};

// Write the names of what is being logged
template<typename Container>
inline void CSVLogger::writeNames(const Container& elements, const std::vector<const Measurement*>& oriMeasurements) {

	bool shouldWriteNames{ false };

	if (_wroteNames) {
		if (elements.size() + countAutoAddedColumns() != _names.size()) { // Header size -> derive
			deriveNewFilename();
			shouldWriteNames = true;
		}
		else {
			size_t i{ 1 }; // Avoid TIME
			for (auto vec : oriMeasurements) {
				if (Utilities::normalize(_names[i]) != Utilities::normalize(vec->boschName) && !Utilities::contains(vec->aliases, _names[i])) {
					deriveNewFilename();
					shouldWriteNames = true;
					break;
				}
				i++;
			}
		}
	}

	// File empty or new derived file
	if (!_wroteNames || shouldWriteNames) {
		_names.clear();
		_names.push_back("TIME");
		_names.insert(_names.end(), elements.begin(), elements.end());
		if (_markerSupport) {
			_names.push_back("MARKER");
		}
		write(Utilities::toString(_names, std::string{ _sep }));
		_wroteNames = true;
	}
	else {
		_wroteUnits = true;
		warnMessage("NEW_LOG");
	}
}

// Write the values (the difference is that the timestamp is added)
template<typename Container>
inline void CSVLogger::writeElements(const Container& elements) {
	if (!_wroteUnits) {
		throw std::logic_error{ "Names and units should be written before the elements in the log file" };
	}
	if (_names.size() - countAutoAddedColumns() != elements.size()) { // -X because _names contains TIME and MARKER
		throw std::logic_error{ "The number of elements should be the same as the number of names" };
	}

	if (_markerSupport) {
		std::string markerV{};
		if (_markerPending) {
			markerV = std::format("marker_{}", ++_markerN);
			_markerPending = false;
		}
		write(std::format("{}{}{}{}{}", getTimestamp(), _sep, Utilities::toString(elements, std::string{ _sep }), _sep, markerV));
	}
	else {
		write(std::format("{}{}{}", getTimestamp(), _sep, Utilities::toString(elements, std::string{ _sep })));
	}
}
