#include "ECUMessageMapping.h"
#include <charconv>
#include <format>
#include <fstream>
#include <vagedc15/Core/Exceptions.h>
#include <vagedc15/Core/Utilities.h>

namespace ECUMessageMapping {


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
	std::map<uint16_t, uint16_t> read(const std::filesystem::path& path)
	{
		if (!std::filesystem::is_regular_file(path)) {
			throw vagedc15::FileNotFoundError{ std::format("The ECU-specific config file does not exist at {} location or is not a file", weakly_canonical(path).string()) };
		}

		std::ifstream catalogFile{ path, std::ios::in };
		return parse(catalogFile);
		
	}

	std::map<uint16_t, uint16_t> parse(std::istream& in) {

		std::map<uint16_t, uint16_t> assoc;

		std::string line;
		size_t i{ 0 };
		while (std::getline(in, line)) {
			i++;

			// Empty lines and commented lines
			const auto trimmed = Utilities::trim(line);
			if (trimmed.empty() || trimmed.front() == '#') continue;

			uint16_t messageNumber{ 0 };
			uint16_t ramAddr{ 0 };

			// read the hex part (message number)
			auto [ptr, err] = std::from_chars(line.data(), line.data() + 4, messageNumber, 16);
			if (err != std::errc{} || ptr != line.data() + 4) {
				throw std::invalid_argument{ std::format("Error decoding hex value from str '{}' at line {}", line, i) };
			}

			// read the hex part (message number)
			auto [ptr2, err2] = std::from_chars(line.data() + 5, line.data() + 9, ramAddr, 16);
			if (err2 != std::errc{} || ptr2 != line.data() + 9) {
				throw std::invalid_argument{ std::format("Error decoding hex value from str '{}' at line {}", line, i) };
			}

			assoc[messageNumber] = ramAddr;

		}

		return assoc;
	}
}
