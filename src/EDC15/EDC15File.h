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
	void findKWP2000TimingsP();
	void patchFileSegmentJump(const std::filesystem::path& path, std::vector<uint8_t> patch, size_t patchAddress, std::vector<uint8_t> padding, size_t callingAddress);
	void patchKWP2000CustomHandler(const std::filesystem::path& finalFile, const std::filesystem::path& handlerBin);
	void writeCustomLoggerToFile();
private:
	void writeTofile(uint32_t startAddr, std::vector<uint8_t> contents);
	static std::vector<PatternByte> parsePattern(std::string_view pattern);
	std::optional<size_t> findPattern(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	bool isEmptyBlock(size_t addr, size_t len, uint8_t emptyByte);
	std::span<const uint8_t> getBlock(size_t addr, size_t len);
	std::vector<size_t> findPatterns(std::string_view pattern, size_t from, std::optional<size_t> max = std::nullopt, SearchDirection dir = SearchDirection::Forward) const;
	static std::vector<uint8_t> readFile(const std::filesystem::path& path);

	void writeFile(const std::filesystem::path& path, const std::vector<uint8_t>& content);

	uint16_t readWord(size_t pos) const;

	std::vector<uint8_t> _flash;
	std::size_t _sizeAsWord;
};

