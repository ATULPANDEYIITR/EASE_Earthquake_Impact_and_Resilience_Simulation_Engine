#include "ease/scenario.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

namespace ease {
namespace {

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

double parseDouble(const std::string& value, const std::string& key,
                   const std::string& source, std::size_t line) {
    if (value.empty() || value.find_first_of(" \t\r\n") != std::string::npos) {
        throw std::runtime_error(source + ":" + std::to_string(line) +
                                 ": invalid numeric value for '" + key + "'");
    }
    std::size_t consumed = 0;
    try {
        const double parsed = std::stod(value, &consumed);
        if (consumed != value.size() || !std::isfinite(parsed)) {
            throw std::invalid_argument("invalid number");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::runtime_error(source + ":" + std::to_string(line) +
                                 ": invalid numeric value for '" + key + "'");
    }
}

std::uint64_t parseUnsigned(const std::string& value, const std::string& key,
                            const std::string& source, std::size_t line) {
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](char character) {
            return character >= '0' && character <= '9';
        })) {
        throw std::runtime_error(source + ":" + std::to_string(line) +
                                 ": invalid non-negative integer for '" + key + "'");
    }
    std::size_t consumed = 0;
    try {
        const auto parsed = std::stoull(value, &consumed);
        if (consumed != value.size()) {
            throw std::invalid_argument("trailing characters");
        }
        return static_cast<std::uint64_t>(parsed);
    } catch (const std::exception&) {
        throw std::runtime_error(source + ":" + std::to_string(line) +
                                 ": invalid non-negative integer for '" + key + "'");
    }
}

}  // namespace

Scenario loadScenario(std::istream& input, const std::string& source_name) {
    Scenario scenario;
    std::set<std::string> seen;
    std::string line_text;
    std::size_t line_number = 0;

    while (std::getline(input, line_text)) {
        ++line_number;
        if (line_text.size() > 4096) {
            throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                     ": line exceeds the 4096-byte scenario limit");
        }
        const auto comment = line_text.find('#');
        if (comment != std::string::npos) {
            line_text.erase(comment);
        }
        const std::string line = trim(line_text);
        if (line.empty()) {
            continue;
        }
        const auto separator = line.find('=');
        if (separator == std::string::npos) {
            throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                     ": expected key=value");
        }
        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        if (key.empty() || value.empty()) {
            throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                     ": key and value must not be empty");
        }
        if (!seen.insert(key).second) {
            throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                     ": duplicate key '" + key + "'");
        }

        if (key == "scenario_name") {
            if (value.size() > 120) {
                throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                         ": scenario_name must be at most 120 characters");
            }
            scenario.name = value;
        } else if (key == "magnitude") {
            scenario.magnitude = parseDouble(value, key, source_name, line_number);
        } else if (key == "depth_km") {
            scenario.depth_km = parseDouble(value, key, source_name, line_number);
        } else if (key == "distance_km") {
            scenario.distance_km = parseDouble(value, key, source_name, line_number);
        } else if (key == "population") {
            scenario.population = parseUnsigned(value, key, source_name, line_number);
        } else if (key == "building_count") {
            scenario.building_count = parseUnsigned(value, key, source_name, line_number);
        } else if (key == "vulnerable_building_fraction") {
            scenario.vulnerable_building_fraction = parseDouble(value, key, source_name, line_number);
        } else if (key == "site_amplification") {
            scenario.site_amplification = parseDouble(value, key, source_name, line_number);
        } else if (key == "preparedness_index") {
            scenario.preparedness_index = parseDouble(value, key, source_name, line_number);
        } else if (key == "response_capacity_index") {
            scenario.response_capacity_index = parseDouble(value, key, source_name, line_number);
        } else if (key == "occupancy_rate") {
            scenario.occupancy_rate = parseDouble(value, key, source_name, line_number);
        } else if (key == "critical_facility_fraction") {
            scenario.critical_facility_fraction = parseDouble(value, key, source_name, line_number);
        } else {
            throw std::runtime_error(source_name + ":" + std::to_string(line_number) +
                                     ": unknown key '" + key + "'");
        }
    }

    if (input.bad()) {
        throw std::runtime_error("could not read scenario file: " + source_name);
    }
    validateScenario(scenario);
    return scenario;
}

}  // namespace ease
