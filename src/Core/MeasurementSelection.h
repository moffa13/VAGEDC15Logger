#pragma once
#include "EDC15/MeasurementCatalog.h"
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

class MeasurementSelection {

public:
	MeasurementSelection(const MeasurementCatalog& catalog, const std::span<const std::string_view> requestedNames);

	// Delete the copy and copy ctor because we store pointers 
	MeasurementSelection& operator=(const MeasurementSelection&) = delete;
	MeasurementSelection(const MeasurementSelection&) = delete;

	MeasurementSelection(MeasurementCatalog&&, const std::vector<std::string>&) = delete;

	const MeasurementCatalog& catalog() const noexcept { return _catalog; }
	const std::vector<std::string_view>& names() const noexcept { return _uniqueNames; }
	const std::vector<const Measurement*>& measurements() const noexcept { return _measurements; }
	const std::vector<size_t>& widths() const noexcept { return _widths; }
	const std::vector<uint16_t>& logVariables() const noexcept { return _logVariables; }

	size_t size() const noexcept { return _measurements.size(); }
	bool empty() const noexcept { return _measurements.empty(); }
private:
	void filterNames(const std::span<const std::string_view> requestedNames);
	const MeasurementCatalog& _catalog;
	std::vector<std::string_view> _uniqueNames;
	std::vector<const Measurement*> _measurements;
	std::vector<size_t> _widths;
	std::vector<uint16_t> _logVariables;

};