#include "Logger.h"
#include "MeasurementCatalog.h"
#include "Utilities.h"

#include <format>
#include <fstream>
#include <map>
#include <charconv>


/// <summary>
/// Builds the catalog from a message definition file.
/// </summary>
/// <param name="path">Path to the message definition file. Each line holds a message
/// number, a Bosch symbol name, a conversion routine name and a description.</param>
MeasurementCatalog::MeasurementCatalog(const std::filesystem::path& path)
{

	loadCatalog(path);

}

/// <summary>
/// Receives the ECU-specific map that maps each VAG message number to an ECU RAM address.
/// Entries whose message number is absent from the map keep their default RAM variable
/// and are reported through the logger.
/// </summary>
/// <param name="association">The map that associates message->ramAddr</param>
void MeasurementCatalog::assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association)
{

	for (auto& item : _items) {
		auto assocRes = association.find(item.number);
		if (assocRes != association.end()) {
			item.ramVariable = assocRes->second;
		}
		else {
			Logger::warning("A generic VAG message was not associated to any ram variable in the ECU");
		}
	}

}

/// <summary>
/// Scales a raw ECU word into its physical value and renders it as text.
/// </summary>
/// <param name="value">Raw 16-bit word as returned by read_ram, in ECU internal units.</param>
/// <param name="measurement">Descriptor supplying the scaling, decimal count and unit.
/// Must not be null.</param>
/// <returns>The physical value followed by its unit, e.g. "1250 rpm".</returns>
std::string MeasurementCatalog::rawToPhysicalValue(uint16_t value, const Measurement* measurement)
{
	return std::format("{:.{}f} {}", measurement->toPhysical(value), measurement->conversionInfo.decimals, measurement->conversionInfo.unit);
}

/// <summary>
/// Scales a batch of raw ECU words and renders them as a single comma-separated line,
/// suitable for one row of a log file.
/// </summary>
/// <param name="values">Raw words in the same order as the requested measurements.</param>
/// <param name="measurements">Descriptors matching the values one-to-one. Must be the
/// same size as <paramref name="values"/> and contain no null entry.</param>
/// <returns>The formatted values joined by ", ", or an empty string when no value is given.</returns>
/// <exception cref="std::runtime_error">The two containers have different sizes,
/// meaning the ECU reply did not match the request.</exception>
std::string MeasurementCatalog::rawToPhysicalValues(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements)
{

	if (values.size() != measurements.size()) {
		throw std::runtime_error{ "Number of received values is not the same as requested measurements" };
	}

	std::string res;
	size_t i{ 0 };
	for (const auto measurement : measurements) {
		res += std::format("{}, ", rawToPhysicalValue(values[i], measurement));
		i++;
	}
	if (!res.empty())
		res.resize(res.size() - 2);

	return res;
}

/// <summary>
/// Reads the ECU-specific message-to-RAM mapping from disk. The file is line based and
/// each line is expected to hold two 4-digit hex fields separated by one character,
/// the message number then the RAM address.
/// </summary>
/// <param name="path">Path to the ECU-specific config file.</param>
/// <returns>The message number to RAM address mapping, ready to be handed to
/// assocRamVToMsgNumber. Later duplicates of a message number override earlier ones.</returns>
/// <exception cref="std::runtime_error">The path does not designate an existing regular file.</exception>
/// <exception cref="std::invalid_argument">A line does not hold two well-formed hex fields
/// at the expected offsets.</exception>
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

/// <summary>
/// Looks up a measurement by its Bosch symbol name or by one of its aliases.
/// The lookup is insensitive to whatever Utilities::normalize folds away.
/// </summary>
/// <param name="name">Symbol name or alias, e.g. "dzmNmit".</param>
/// <returns>A reference to the catalog entry. It stays valid until the catalog is reloaded.</returns>
/// <exception cref="std::logic_error">No entry carries that name or alias.</exception>
const Measurement& MeasurementCatalog::getFromName(std::string const& name) const
{

	auto resAlias = _byName.find(Utilities::normalize(name));

	if (resAlias == _byName.end()) {
		throw std::logic_error{ std::format("The catalog has no variable with name or alias ({})", name) };
	}

	return _items.at(resAlias->second);
}

/// <summary>
/// Fills the catalog from the message definition file and builds the name index.
/// RAM addresses are deliberately left at zero here, since they are ECU-specific and
/// come later through assocRamVToMsgNumber.
/// </summary>
/// <param name="path">Path to the message definition file. Each line is expected to be
/// "0xNNNN boschName conversionName description", fields separated by single spaces.</param>
/// <exception cref="std::runtime_error">The path does not designate an existing regular file.</exception>
/// <exception cref="std::invalid_argument">A line does not hold a well-formed hex message
/// number at the expected offset.</exception>
void MeasurementCatalog::loadCatalog(const std::filesystem::path& path)
{

	if (!std::filesystem::is_regular_file(path)) {
		throw std::runtime_error{ std::format("The message definition file does not exist at {} location or is not a file", weakly_canonical(path).string()) };
	}

	std::fstream catalogFile{ path, std::ios::in };

	std::string line;
	while (std::getline(catalogFile, line)) {

		size_t idx;

		Measurement measurement;

		// The ram variable is not meant to be filled by this catalog, 
		// see MeasurementCatalog::assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association)
		measurement.ramVariable = 0; 


		uint16_t messageNumber{ 0 };

		// read the hex part
		auto [ptr, err] = std::from_chars(line.data() + 2, line.data() + 6, messageNumber, 16);
		if (err != std::errc{} || ptr != line.data() + 6) {
			throw std::invalid_argument{ std::format("Error decoding hex value from str '{}'", line) };
		}

		measurement.number = messageNumber;

		size_t index{ 7 };

		measurement.boschName = line.substr(index, line.find_first_of(' ', index) - index);
		const auto normalizedName = Utilities::normalize(measurement.boschName);

		index += measurement.boschName.size() + 1;

		std::string conversion{ line.substr(index, line.find_first_of(' ', index) - index) };
		measurement.conversions.push_back(conversion);

		// If the bosch name has already been seen
		// This is necessary because 
		// for example "anmWTF" appears 3 times in the catalog
		// If this is the case, we add the new conversion name and go to next line
		auto checkName = _byName.find(normalizedName);
		if (checkName != _byName.end()) {
			idx = checkName->second;
			auto& existingMeasurement = _items[idx];
			existingMeasurement.conversions.push_back(measurement.conversions[0]);
			continue;
		}

		index += conversion.size() + 1;

		measurement.description = line.substr(index, line.size() - index);

		setConversionInfos(measurement);

		 idx = _items.size();
		_byName[normalizedName] = idx;

		_items.push_back(std::move(measurement));

	}

}

/// <summary>
/// Derives the scaling parameters of a measurement from the name of its Bosch conversion
/// routine, so that raw ECU words can later be turned into physical units.
/// Conversion names that are not handled leave conversionInfo untouched.
/// </summary>
/// <param name="measurement">Entry whose conversion field is already set; its
/// conversionInfo is filled in place.</param>
void MeasurementCatalog::setConversionInfos(Measurement& measurement)
{

	if (Utilities::contains(measurement.conversions, "xcdCARBN")) { // RPM
		measurement.conversionInfo.factor = 1.0;
		measurement.conversionInfo.offset = 0.0;
		measurement.conversionInfo.decimals = 0;
		measurement.conversionInfo.unit = "rpm";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBT") || Utilities::contains(measurement.conversions, "xcdUMRT")) { // Temperatures (air, coolant)
		measurement.conversionInfo.factor = 0.1;
		measurement.conversionInfo.offset = -273.15;
		measurement.conversionInfo.unit = "°C";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBD")) { // Intake manifold pressure
		measurement.conversionInfo.factor = 1;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.unit = "mbar";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRUA")) { // Voltage
		measurement.conversionInfo.factor = 0.020315;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.unit = "V";
	}

}