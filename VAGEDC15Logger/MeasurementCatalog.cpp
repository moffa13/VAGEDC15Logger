#include "MeasurementCatalog.h"
#include "Logger.h"
#include "Utilities.h"

#include <map>
#include <fstream>


MeasurementCatalog::MeasurementCatalog(const std::filesystem::path& path)
{
	
	loadCatalog(path);

}

void MeasurementCatalog::assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association)
{
	
	for (auto& item : _items) {
		auto assocRes = association.find(item.number);
		if (assocRes != association.end()) {
			item.ramVariable = assocRes->second;
		}
		else {
			Logger::error("A VAG message has not associated ram variable");
		}
	}

}

std::map<uint16_t, uint16_t> MeasurementCatalog::readAssocRamVToMsgNumberFromFile(const std::filesystem::path& path)
{

	if (!std::filesystem::is_regular_file(path)) {
		throw std::runtime_error{ std::format("The ECU-specific config file does not exist at {} location or is not a file", weakly_canonical(path).string()) };
	}

	std::map<uint16_t, uint16_t> assoc;
	std::fstream catalogFile{ path, std::ios::in };

	std::string line;
	while (std::getline(catalogFile, line)) {

		size_t index{ 0 };

		uint16_t messageNumber{ 0 };
		uint16_t ramAddr{ 0 };

		// read the hex part (message number)
		auto [ptr, err] = std::from_chars(line.data(), line.data() + 4, messageNumber, 16);
		if (err != std::errc{} || ptr != line.data() + 4) {
			throw std::invalid_argument{ std::format("Error decoding hex value from str '{}'", line) };
		}

		// read the hex part (message number)
		auto [ptr2, err2] = std::from_chars(line.data() + 5, line.data() + 9, ramAddr, 16);
		if (err2 != std::errc{} || ptr2 != line.data() + 9) {
			throw std::invalid_argument{ std::format("Error decoding hex value from str '{}'", line) };
		}

		assoc[messageNumber] = ramAddr;

	}

	return assoc;
}

const Measurement& MeasurementCatalog::getFromName(std::string const& name) const
{

	auto resAlias = _byName.find(Utilities::normalize(name));

	if (resAlias == _byName.end()) {
		throw std::logic_error{std::format("The catalog has no variable with name or alias ({})", name)};
	}

	return _items.at(resAlias->second);
}

void MeasurementCatalog::loadCatalog(const std::filesystem::path& path)
{

	if (!std::filesystem::is_regular_file(path)) {
		throw std::runtime_error{ std::format("The message definition file does not exist at {} location or is not a file", weakly_canonical(path).string()) };
	}

	std::fstream catalogFile{ path, std::ios::in };

	std::string line;
	while (std::getline(catalogFile, line)) {

		Measurement measurement;
		measurement.ramVariable = 0; // The ram variable is not meant to be filled by this catalog
		

		uint16_t messageNumber{ 0 };

		// read the hex part
		auto [ptr, err] = std::from_chars(line.data() + 2, line.data() + 6, messageNumber, 16);
		if (err != std::errc{} || ptr != line.data() + 6) {
			throw std::invalid_argument{ std::format("Error decoding hex value from str '{}'", line) };
		}

		measurement.number = messageNumber;

		size_t index{ 7 };

		measurement.boschName = line.substr(index, line.find_first_of(' ', index) - index);

		index += measurement.boschName.size() + 1;

		measurement.conversion = line.substr(index, line.find_first_of(' ', index) - index);

		index += measurement.conversion.size() + 1;

		measurement.description = line.substr(index, line.size() - index);


		size_t idx = _items.size();
		_byName[Utilities::normalize(measurement.boschName)] = idx;


		_items.push_back(std::move(measurement));

	}

}
