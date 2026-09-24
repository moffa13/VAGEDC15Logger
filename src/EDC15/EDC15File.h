#pragma once

#include <vector>
#include <filesystem>
#include <string_view>
#include <map>
#include <span>
#include <optional>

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
	static std::vector<uint8_t> readFile(const std::filesystem::path& path);
	static constexpr size_t flashToECUOffset = 0x80000;
	static constexpr size_t flashSize = 0x80000;
protected:
	std::vector<uint8_t> _flash;
	void writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& content);
	bool isEmptyBlock(size_t addr, size_t len, uint8_t emptyByte);
	std::optional<size_t> findPattern(const std::vector<PatternByte>& pat, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	std::optional<size_t> findPattern(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	std::vector<size_t> findPatterns(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	std::vector<size_t> findPatterns(const std::vector<PatternByte>& pat, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	static std::vector<PatternByte> containerToPatternByte(std::span<uint8_t> span);
	static std::vector<PatternByte> parsePattern(std::string_view pattern);
private:
	std::span<const uint8_t> getBlock(size_t addr, size_t len);
	uint16_t readWord(size_t pos) const;
	std::size_t _sizeAsWord;
};

