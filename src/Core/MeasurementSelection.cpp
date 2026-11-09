#include "MeasurementSelection.h"
#include <algorithm>
#include <span>
#include <string_view>
#include <unordered_set>
#include <vagedc15/Logging/Logger.h>

MeasurementSelection::MeasurementSelection(const MeasurementCatalog& catalog, const std::span<const std::string_view> requestedNames) : _catalog(catalog)
{
    filterNames(requestedNames);
}

void MeasurementSelection::filterNames(const std::span<const std::string_view> requestedNames)
{
    _measurements.reserve(requestedNames.size());
    _widths.reserve(requestedNames.size());
    _uniqueNames.reserve(requestedNames.size());
    _logVariables.reserve(requestedNames.size());

    std::unordered_set<const Measurement*> seen;
    seen.reserve(requestedNames.size());

    for (const auto& var : requestedNames) {

        // Try to get address early to inform user it does not exist
        const auto& measurement = _catalog.getFromName(var);

        if (!measurement.ramVariable) {
            Logger::warning("The bosch name '{}', used using '{}' has no associated ram variable in the ECU", measurement.boschName, var);
            continue;
        }

        if (!seen.insert(&measurement).second) {
            Logger::warning("Variable '{}' already requested, ignoring duplicate", var);
            continue;
        }

        // Create a human readable value from a measurement, that will give e.g 1250rpm
        auto testMeasuremenHR = _catalog.rawToPhysicalValue(9999, &measurement);
        // Create a vector containing the biggest size between the name and the HR value
        _widths.push_back((std::max)({ var.size(), testMeasuremenHR.size(), size_t{8} }));

        _logVariables.push_back(*(measurement.ramVariable));
        _measurements.push_back(&measurement);
        _uniqueNames.push_back(var);
    }
    
    
}
