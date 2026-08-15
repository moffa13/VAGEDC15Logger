#pragma once

#include <filesystem>
#include <unordered_map>

class Config {

public:
		Config();
		Config(std::filesystem::path path, bool saveIfNoFile = false);
		template<typename T>
		T readKey(const std::string& name) const;
private:
	std::filesystem::path _path;
	std::unordered_map<std::string, std::string> _parameters;
	void readConfig();
	void saveConfig();
	void defaultValue();
};

template<typename T>
inline T Config::readKey(const std::string& name) const
{

	auto it = _parameters.find(name);

	if (it == _parameters.end()) {
		throw std::runtime_error{std::format("No key named {} in config", name)};
	}

	const std::string& val = it->second;

	if constexpr (std::is_same<T, std::string>()) {
		return val;
	}
	else if constexpr (std::is_same<T, bool>()) {
		return val == "1" || val == "true" || val == "yes";
	}
	else {
		T value{};
		auto [it, err] = std::from_chars(val.data(), val.data() + val.size(), value);
		if (err != std::errc{} || it != val.data() + val.size()) {
			throw std::runtime_error{std::format("Invalid value for {} -> {}", name, val)};
		}
		return value;
	}
}
