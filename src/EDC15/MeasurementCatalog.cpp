#include "EDC15/MeasurementCatalog.h"
#include <charconv>
#include <format>
#include <fstream>
#include <map>
#include <vagedc15/Core/Utilities.h>
#include <vagedc15/Logging/Logger.h>


/// <summary>
/// Builds the catalog from a message definition file.
/// </summary>
/// <param name="path">Path to the message definition file. Each line holds a message
/// number, a Bosch symbol name, a conversion routine name and a description.</param>
MeasurementCatalog::MeasurementCatalog(const std::filesystem::path& path)
{
	if (!std::filesystem::is_regular_file(path)) {
		throw std::runtime_error{ std::format("The message definition file does not exist at {} location or is not a file", weakly_canonical(path).string()) };
	}

	std::fstream catalogFile{ path, std::ios::in };
	loadCatalog(catalogFile);

}

MeasurementCatalog::MeasurementCatalog(std::istream& stream)
{
	loadCatalog(stream);
}

/// <summary>
/// Receives the ECU-specific map that maps each VAG message number to an ECU RAM address,
/// and resolves every catalog entry against it.
///
/// A single measurement may carry several VAG message numbers; they are all looked up, and
/// all of them are expected to resolve to the same RAM address. If two numbers of the same
/// measurement point to different addresses, the ECU binary contradicts the catalog and the
/// function throws.
///
/// A measurement whose numbers are all absent from the map is not available on this ECU:
/// its RAM variable is left empty and the entry is reported at debug level.
///
/// A message number of the map that matches no measurement of the catalog means the catalog
/// is missing an entry that this ECU exposes; it is also reported at debug level.
///
/// The function can be called again with another map: previous associations are cleared first.
/// </summary>
/// <param name="association">The map that associates message->ramAddr</param>
/// <exception cref="std::runtime_error">
/// Two message numbers of the same measurement resolve to different RAM addresses.
/// </exception>
void MeasurementCatalog::associateECUSpecificBranching(std::map<uint16_t, uint16_t> const& association)
{
	// Message numbers of the map that matched at least one catalog entry
	std::unordered_set<uint16_t> matchedNumbers;

	for (auto& item : _items) {

		// Forget a previous association, so that calling this twice gives the same result
		item.ramVariable.reset();

		for (auto number : item.numbers) {

			auto assocRes = association.find(number);
			if (assocRes == association.end())
				continue;

			matchedNumbers.insert(number);

			// Found a second ID that points to a different variable in the ECU, throw
			if (item.ramVariable && assocRes->second != *item.ramVariable) {
				throw std::runtime_error{ std::format("The message IDs of bosch name '{}' point to at least two different ram variables (0x{:04X}) and (0x{:04X})",
										item.boschName, assocRes->second, *item.ramVariable) };
			}
			item.ramVariable = assocRes->second;
		}

		if (!item.ramVariable) {
			Logger::debug("'{}' ({}) has no matching ram variable in this ECU", item.boschName, item.description);
		}
	}

	// Reverse check: what the ECU exposes but the catalog doesn't know
	for (const auto& [number, ramAddr] : association) {
		if (!matchedNumbers.contains(number)) {
			Logger::debug("VAG message {:04X} (ram 0x{:04X}) has no matching entry in the catalog", number, ramAddr);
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
std::string MeasurementCatalog::rawToPhysicalValue(uint16_t value, const Measurement* measurement) const
{
	return std::format("{} {}", measurement->toPhysical(value), measurement->conversionInfo.unit);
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
std::vector<std::string> MeasurementCatalog::rawToPhysicalValues(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements) const
{

	if (values.size() != measurements.size()) {
		throw std::runtime_error{ "Number of received values is not the same as requested measurements" };
	}

	std::vector<std::string> res;
	size_t i{ 0 };
	for (const auto measurement : measurements) {
		res.push_back(rawToPhysicalValue(values[i], measurement));
		i++;
	}

	return res;
}

/// <summary>
/// Turns raw values into meaningful values but without the unit.
/// This is particularly useful to output in a CSV log
/// </summary>
/// <param name="values">The raw values directly out of the ECU's memory</param>
/// <param name="measurements">Descriptors matching the values one-to-one. Must be the
/// same size as <paramref name="values"/> and contain no null entry.</param>
/// <returns>A vector containing all values represented by strings</returns>
std::vector<std::string> MeasurementCatalog::rawToPhysicalValuesNoUnit(const std::vector<uint16_t>& values, const std::vector<const Measurement*>& measurements) const
{

	if (values.size() != measurements.size()) {
		throw std::runtime_error{ "Number of received values is not the same as requested measurements" };
	}

	std::vector<std::string> res;

	size_t i{ 0 };
	for (const auto measurement : measurements) {
		res.push_back(measurement->toPhysical(values[i]));
		i++;
	}

	return res;
}

const std::vector<Measurement>& MeasurementCatalog::getCatalog() const
{
	return _items;
}

/// <summary>
/// Looks up a measurement by its Bosch symbol name or by one of its aliases.
/// The lookup is insensitive to whatever Utilities::normalize folds away.
/// </summary>
/// <param name="name">Symbol name or alias, e.g. "dzmNmit".</param>
/// <returns>A reference to the catalog entry. It stays valid until the catalog is reloaded.</returns>
/// <exception cref="std::logic_error">No entry carries that name or alias.</exception>
const Measurement& MeasurementCatalog::getFromName(const std::string_view name) const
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
void MeasurementCatalog::loadCatalog(std::istream& stream)
{

	std::unordered_map<uint16_t, std::string> numberOwner;
	std::string line;
	size_t i{ 0 };
	while (std::getline(stream, line)) {

		// Empty lines and commented lines
		const auto trimmed = Utilities::trim(line);
		if (trimmed.empty() || trimmed.front() == '#') continue;


		size_t idx;
		auto splitLine = Utilities::split(line, ';');

		if (splitLine.size() < 4) {
			throw std::runtime_error{ std::format("Catalog file badly formatted at line {}, at least 4 elements needed.", i)};
		}


		const auto normalizedName = Utilities::normalize(Utilities::trim(splitLine[1]));

		Measurement measurement;
		// The ram variable is not meant to be filled by this catalog, 
		// see MeasurementCatalog::assocRamVToMsgNumber(std::map<uint16_t, uint16_t> const& association)
		// measurement.ramVariable = 0xXXXX;

		// If the bosch name has already been seen
		// This is necessary because 
		// for example "anmWTF" appears 3 times in the catalog
		// If this is the case, we add the new conversion name and go to next line
		auto checkName = _byName.find(normalizedName);
		if (checkName != _byName.end()) {
			idx = checkName->second;
			// Check that if a bosch name already exists, the real bosch name is the same
			// That avoids using a bosch name as an alias to a wrong line
			auto fetchedNormalized = Utilities::normalize(_items[idx].boschName);
			if (normalizedName != fetchedNormalized) {
				throw std::runtime_error{ std::format("An bosch name ({}) was previously declared as an alias of another bosch name ({})", normalizedName, fetchedNormalized) };
			}
		}
		else {
			idx = _items.size();
			_byName[normalizedName] = idx;

			measurement.boschName = Utilities::trim(splitLine[1]);

			measurement.description = Utilities::trim(splitLine[3]);

			_items.push_back(std::move(measurement));
		}

		Measurement& measurementRef = _items[idx];

		uint16_t messageNumber{ 0 };

		const auto msgN = Utilities::trim(splitLine[0]);

		// read the hex part
		auto [ptr, err] = std::from_chars(msgN.data() + 2, msgN.data() + msgN.size(), messageNumber, 16);
		if (err != std::errc{} || ptr != msgN.data() + msgN.size()) {
			throw std::invalid_argument{ std::format("Error decoding hex value from str '{}'", line) };
		}

		measurementRef.numbers.insert(messageNumber);

		{
			// Make sure there is not two lines with the same number and different bosch name
			auto [it, inserted] = numberOwner.try_emplace(messageNumber, measurementRef.boschName);
			if (!inserted && it->second != measurementRef.boschName) {
				throw std::runtime_error{ std::format(
					"Message number 0x{:04X} is claimed by both '{}' and '{}'",
					messageNumber, it->second, measurementRef.boschName) };
			}
		}

		std::string conversion{ Utilities::trim(splitLine[2]) };

		measurementRef.conversions.insert(conversion);

		setConversionInfos(measurementRef);

		
		// Handling aliases
		// They are added in the map
		// So for example _byName[rpm] works
		// Do not enter if alias section is empty, line should look like that
		// "0x000C; dzmNmit; xcdCARBN; Engine speed;" with the ";" at the end
		// Only empty aliases are not allowed, like
		// "0x000C; dzmNmit; xcdCARBN; Engine speed;a|" or,
		// "0x000C; dzmNmit; xcdCARBN; Engine speed; rpm||engine-speed"
		if (splitLine.size() > 4 && !Utilities::trim(splitLine[4]).empty()) {

			// Multiple aliases possible
			const auto aliases = Utilities::split(splitLine[4], '|');
			for (const auto& alias : aliases) {

				// Normalize the alias
				const auto normalizedAlias = Utilities::normalize(Utilities::trim(alias));

				if (normalizedAlias.empty()) {
					throw std::invalid_argument{ std::format("Found empty alias or syntax error at line {}", i)};
				}

				// If the Measurement does not exist from a previous line e.g
				// ... dzmNmit; xcdCARBN ... ; alias1 | alias2
				// ... dzmNmit; xcdUMRN ... ; alias2
				if (!Utilities::contains(measurementRef.aliases, normalizedAlias)) {
					measurementRef.aliases.push_back(normalizedAlias);

					{
						// Do not allow the alias to overwrite another measurement 
						// Means same alias for 2 names
						auto [it, inserted] = _byName.try_emplace(normalizedAlias, idx);

						// if there is already an entry with that alias AND it does not point to the same bosch name
						if (!inserted && measurementRef.boschName != _items[it->second].boschName) {
							throw std::invalid_argument{ std::format(
								"Alias '{}' of '{}' collides with '{}' (line {})",
								normalizedAlias, measurementRef.boschName, _items[it->second].boschName, i) };
						}
					}
					
				}
			}
		}
		i++;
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

	
	// Translates DPP value into the current map (used for multimap)
	if (measurement.boschName == "codeblock") {
		measurement.useFactorOffset = false;
		measurement.conversionTable[0x34] = "Codeblock 1 (map 1)";
		measurement.conversionTable[0x36] = "Codeblock 1 (map 1)";
		measurement.conversionTable[0x38] = "Codeblock 2 (map 2)";
		measurement.conversionTable[0x39] = "Codeblock 2 (map 2)";
		measurement.conversionTable[0x3C] = "Codeblock 3 (map 3)";
		measurement.conversionInfo.unit = "";
	}
	// Special case of bit value e.g (0:brake, 3:brake switch, 6:clutch)
	else if (measurement.boschName == "xcmSCHALT1") {
		measurement.useFactorOffset = false;
		measurement.conversionTable[0] = "Bit: A/C";
		measurement.conversionTable[3] = "Bit: Road speed sensor";
		measurement.conversionTable[4] = "Bit: Kickdown";
		measurement.conversionTable[6] = "Bit: Raised Idle";
		measurement.conversionInfo.unit = "";
	}

	else if (measurement.boschName == "xcmSCHALT2") {
		measurement.useFactorOffset = false;
		measurement.conversionTable[0] = "Bit: Brake";
		measurement.conversionTable[3] = "Bit: Brake Switch";
		measurement.conversionTable[6] = "Bit: Clutch";
		measurement.conversionInfo.unit = "";
	}


	
	if (Utilities::contains(measurement.conversions, "xcdCARBN")) { // RPM
		measurement.conversionInfo.factor = 1.0;
		measurement.conversionInfo.offset = 0.0;
		measurement.conversionInfo.decimals = 0;
		measurement.conversionInfo.unit = "rpm";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBT") || Utilities::contains(measurement.conversions, "xcdUMRT")) { // Temperatures (air, coolant)
		measurement.conversionInfo.factor = 0.1;
		measurement.conversionInfo.offset = -273.15;
		measurement.conversionInfo.unit = "deg C";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBD") || Utilities::contains(measurement.conversions, "xcdUMRD")) { // Intake manifold pressure
		measurement.conversionInfo.factor = 1;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.unit = "mbar";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRUA")) { // Voltage
		if (Utilities::contains(std::vector<std::string>{ "anmPW2", "anmLM2", "anmLD2" }, measurement.boschName)) {
			measurement.conversionInfo.factor = 0.00507875;
		}
		else if (measurement.boschName == "anmU_REF") {
			measurement.conversionInfo.factor = 0.0101575;
		}
		else {
			measurement.conversionInfo.factor = 0.020315;
		}
		
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.unit = "V";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBP")) { // Pedal position
		measurement.conversionInfo.factor = 0.01;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.unit = "%";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRE")) { // N75
		measurement.conversionInfo.factor = -0.01;
		measurement.conversionInfo.offset = 100;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "%";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRM")) { // Injection value
		measurement.conversionInfo.factor = 0.01;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "mg/str";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBV")) { // Speed kph
		measurement.conversionInfo.factor = 0.01;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "km/h";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRB")) { // Acceleration m/s2
		measurement.conversionInfo.factor = 0.085;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.decimals = 3;
		measurement.conversionInfo.unit = "m/s^2";
	}
	else if (Utilities::contains(measurement.conversions, "xcdCARBL")) { // Air mass (unsure it works)
		measurement.conversionInfo.factor = 1;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "mg/s";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRW")) { // Injection
		measurement.isSigned = true;
		measurement.conversionInfo.factor = 0.023438;
		measurement.conversionInfo.offset = 0;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "°";
	}
	else if (Utilities::contains(measurement.conversions, "xcdUMRWR")) { // SOI
		measurement.isSigned = true;
		measurement.conversionInfo.factor = -0.023438;
		measurement.conversionInfo.offset = 78;
		measurement.conversionInfo.decimals = 2;
		measurement.conversionInfo.unit = "° BTDC";
	}
	// FIX THE UMR1 UMR256 PROBLEM!!

}