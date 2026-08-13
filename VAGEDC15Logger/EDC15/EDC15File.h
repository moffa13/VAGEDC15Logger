#pragma once

#include <vector>
#include <filesystem>
#include <string_view>
#include <map>

enum class SearchDirection { Forward, Backward };

struct PatternByte {
	uint8_t value{};
	bool wildcard{};
};

class EDC15File
{
public:
	EDC15File(std::filesystem::path const& path);
	std::map<uint16_t, uint16_t> getMessageToRamAddrFromMap();
	void writeVagMessagesToFile(const std::filesystem::path& path);
	void findKWP2000TimingsP();
	void writeCustomLoggerToFile();
private:
	void writeTofile(uint32_t startAddr, std::vector<uint8_t> contents);
	static std::vector<PatternByte> parsePattern(std::string_view pattern);
	std::optional<size_t> findPattern(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	std::vector<size_t> findPatterns(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	static std::vector<uint16_t> readFile(const std::filesystem::path& path);
	static std::vector<uint8_t> readFileAsByteArray(const std::filesystem::path& path);

	std::vector<uint16_t> _flash;
	std::vector<uint8_t> _flashAsByte;
};

