#include "CSVLogger.h"
#include "EDC15/MeasurementCatalog.h"
#include <sstream>
#include <vector>
#include <chrono>
#include <format>

CSVLogger::CSVLogger(const std::filesystem::path& path, char separator) : _sep(separator), _path(path.string())
{
    _start = std::chrono::steady_clock::now();
    if (!std::filesystem::is_regular_file(path)) {
        std::ofstream{path};
    }
    else {
        _fileAlreadyExists = true;
    }

    _file.open(path, std::ios::in | std::ios::out | std::ios::ate);

    if (_file.tellp() > 0) {
        setHeaderFromFile();
    }
}

void CSVLogger::deriveNewFilename()
{

    auto now = std::chrono::system_clock::now();
    auto local = std::chrono::current_zone()->to_local(now);
    auto ts = std::format("{}.{:%d-%m-%y-%H-%M-%S}.csv", _path, std::chrono::floor<std::chrono::seconds>(local));
    _file = std::fstream{ ts, std::ios::out | std::ios::trunc };
    _hasDerivedFilename = true;
}

std::string CSVLogger::getTimestamp() const {
    auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now() - _start).count();

    return std::format("{}.{:03}", ms / 1000, ms % 1000);
}

void CSVLogger::setHeaderFromFile()
{
    
    _file.seekg(0);
    std::string names{};
    std::getline(_file, names);
    _names = Utilities::split(names, _sep);
    _wroteNames = true;

    _file.clear();
    _file.seekp(0, std::ios::end);
}

void CSVLogger::write(std::string_view str) {
	_file.write(str.data(), str.size());
    _file.write("\n", 1);
    _file.flush();
}

void CSVLogger::writeUnits(const std::vector<const Measurement*>& measurements) {
    if (_wroteUnits) return;
    if (!_wroteNames) {
        throw std::logic_error{ "Names should be written before the units in the log file" };
    }

    // -1 because of TIME
    if (_names.size() -1 != measurements.size()) {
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

    warnMessage("CONNECTION_LOST");

}

void CSVLogger::warnMessage(std::string message)
{
    // -1 because of TIME
    writeElements(std::vector<std::string>(_names.size() - 1, std::move(message)));

}
