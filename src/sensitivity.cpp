#include "ease/sensitivity.hpp"

#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace ease {
namespace {

constexpr std::size_t kMinimumSensitivitySteps = 2;
constexpr std::size_t kMaximumSensitivitySteps = 101;

void setParameter(Scenario& scenario, const std::string& parameter, double value) {
    if (parameter == "magnitude") {
        scenario.magnitude = value;
    } else if (parameter == "depth_km") {
        scenario.depth_km = value;
    } else if (parameter == "distance_km") {
        scenario.distance_km = value;
    } else if (parameter == "vulnerable_building_fraction") {
        scenario.vulnerable_building_fraction = value;
    } else if (parameter == "site_amplification") {
        scenario.site_amplification = value;
    } else if (parameter == "preparedness_index") {
        scenario.preparedness_index = value;
    } else if (parameter == "response_capacity_index") {
        scenario.response_capacity_index = value;
    } else if (parameter == "occupancy_rate") {
        scenario.occupancy_rate = value;
    } else if (parameter == "critical_facility_fraction") {
        scenario.critical_facility_fraction = value;
    } else {
        throw std::invalid_argument(
            "unsupported sensitivity parameter '" + parameter +
            "'; supported parameters: magnitude, depth_km, distance_km, "
            "vulnerable_building_fraction, site_amplification, preparedness_index, "
            "response_capacity_index, occupancy_rate, critical_facility_fraction");
    }
}

std::string csvField(const std::string& value) {
    std::string safe_value = value;
    const auto first_non_space = safe_value.find_first_not_of(" \t\r\n");
    if (first_non_space != std::string::npos &&
        std::string("=+-@").find(safe_value[first_non_space]) != std::string::npos) {
        safe_value.insert(0, "'");
    }

    if (safe_value.find_first_of(",\"\r\n") == std::string::npos) {
        return safe_value;
    }

    std::string escaped;
    escaped.reserve(safe_value.size() + 2);
    escaped.push_back('"');
    for (const char character : safe_value) {
        if (character == '"') {
            escaped.push_back('"');
        }
        escaped.push_back(character);
    }
    escaped.push_back('"');
    return escaped;
}

}  // namespace

std::vector<SensitivityPoint> runSensitivity(
    const Scenario& scenario,
    const std::string& parameter,
    double start_value,
    double end_value,
    std::size_t steps) {
    if (steps < kMinimumSensitivitySteps || steps > kMaximumSensitivitySteps) {
        throw std::invalid_argument("sensitivity steps must be between 2 and 101");
    }

    validateScenario(scenario);

    Scenario start_check = scenario;
    setParameter(start_check, parameter, start_value);
    validateScenario(start_check);

    Scenario end_check = scenario;
    setParameter(end_check, parameter, end_value);
    validateScenario(end_check);

    std::vector<SensitivityPoint> points;
    points.reserve(steps);

    for (std::size_t index = 0; index < steps; ++index) {
        const double fraction = static_cast<double>(index) /
                                static_cast<double>(steps - 1);
        const double value = index == 0
            ? start_value
            : (index + 1 == steps
                ? end_value
                : start_value + (end_value - start_value) * fraction);

        Scenario current = scenario;
        setParameter(current, parameter, value);
        points.push_back({value, simulate(current)});
    }

    return points;
}

std::string renderSensitivityCsv(
    const Scenario& scenario,
    const std::string& parameter,
    const std::vector<SensitivityPoint>& points) {
    std::ostringstream output;
    output << "scenario_name,parameter,parameter_value,peak_ground_acceleration_g,"
              "expected_damaged_buildings,expected_severe_or_collapsed_buildings,"
              "expected_critical_facilities_severe_or_worse,"
              "weighted_occupant_exposure_indicator_people_equivalent,"
              "structural_damage_index_percent,resilience_score_0_to_100\n";
    output << std::setprecision(10);

    const std::string scenario_name = csvField(scenario.name);
    const std::string parameter_name = csvField(parameter);
    for (const auto& point : points) {
        output << scenario_name << ',' << parameter_name << ','
               << point.parameter_value << ','
               << point.results.peak_ground_acceleration_g << ','
               << point.results.expected_damaged_buildings << ','
               << point.results.expected_severe_or_collapsed_buildings << ','
               << point.results.expected_critical_facilities_severe_or_worse << ','
               << point.results.weighted_occupant_exposure_indicator << ','
               << point.results.structural_damage_index_percent << ','
               << point.results.resilience_score << '\n';
    }
    return output.str();
}

}  // namespace ease
