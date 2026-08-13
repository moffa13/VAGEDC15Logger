#include "CSVLogger.h"
#include "MeasurementCatalog.h"
#include <sstream>
#include <vector>
#include <chrono>

CSVLogger::CSVLogger(const std::filesystem::path& path, std::string_view separator) : _file(path, std::ios::out | std::ios::app), _sep(separator)
{
    _start = std::chrono::steady_clock::now();
}

std::string CSVLogger::getTimestamp() const {
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - _start).count();

    return std::format("{}.{:03}", ms / 1000, ms % 1000);
}

void CSVLogger::write(std::string_view str) {
	_file.write(str.data(), str.size());
    _file.write("\n", 2);
    _file.flush();
}

void CSVLogger::writeUnits(const std::vector<const Measurement*>& measurements) {

    if (!_wroteNames) {
        throw std::logic_error{ "Names should be written before the units in the log file" };
    }

    if (_totalSize != measurements.size()) {
        throw std::logic_error{ "The number of units should be the same as the number of names" };
    }

    std::ostringstream oss;
    bool first = true;
    oss << "second" << _sep;
    for (const auto& e : measurements) {
        if (!first) oss << _sep;
        oss << e->conversionInfo.unit;
        first = false;
    }
    write(oss.str());
    _wroteUnits = true;
}

void CSVLogger::warnConnectionLost()
{

    writeElements(std::vector<std::string>(_totalSize, "CONNECTION_LOST"));

}
