#pragma once

#include "Logging/Logger.h"

#include <filesystem>
#include <unordered_map>
#include <format>

class Config {

public:
		Config();
		Config(std::filesystem::path path, bool saveIfNoFile = false);
		template<typename T>
		T readKey(const std::string& name, T defaultV);
		template<typename T>
		T readKey(const std::string& name) const;
private:
	std::filesystem::path _path;
	std::unordered_map<std::string, std::string> _parameters;
	void readConfig();
	void saveConfig();
};

template<typename T>
inline T Config::readKey(const std::string& name, T defaultV)
{
	std::string serialized;
	if constexpr (std::is_same_v<T, std::string>) {
		serialized = defaultV;
	}
	else if constexpr (std::is_same_v<T, char>) {
		serialized = std::string(1, defaultV);
	}
	else if constexpr (std::is_same_v<T, bool>) {
		serialized = defaultV ? "true" : "false";
	}
	else if constexpr (std::is_same_v<T, Logger::Level>) {
		serialized = Logger::lvlToString(defaultV);
	}
	else {
		serialized = std::format("{}", defaultV);
	}

	auto [_, inserted] = _parameters.try_emplace(name, std::move(serialized));
	if (inserted) {
		saveConfig();
		return defaultV;
	}
	return readKey<T>(name);
}

template<typename T>
inline T Config::readKey(const std::string& name) const
{

	auto it = _parameters.find(name);

	if (it == _parameters.end()) {
		throw std::runtime_error{std::format("No key named {} in config", name)};
	}

	const std::string& val = it->second;

	if constexpr (std::is_same_v<T, std::string>) {
		return val;
	}
	else if constexpr (std::is_same_v<T, bool>) {
		return val == "1" || val == "true" || val == "yes";
	}
	else if constexpr (std::is_same_v<T, Logger::Level>) {
		return Logger::parseLogLevel(val);
	}
	else if constexpr (std::is_same_v<T, char>) {
		if (val.size() != 1) {
			throw std::runtime_error{
				std::format("Invalid value for {} -> {} (expected a single character)", name, val) };
		}
		return val[0];
	}
	else {
		T value{};
		auto [ptr, err] = std::from_chars(val.data(), val.data() + val.size(), value);
		if (err != std::errc{} || ptr != val.data() + val.size()) {
			throw std::runtime_error{std::format("Invalid value for {} -> {}", name, val)};
		}
		return value;
	}
}
