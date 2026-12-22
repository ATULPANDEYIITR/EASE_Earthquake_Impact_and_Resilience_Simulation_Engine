#include "ease/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>

namespace ease {
namespace {

constexpr double kLognormalSigma = 0.60;
constexpr double kSqrtTwo = 1.4142135623730950488;

// Illustrative median PGA thresholds (g), not building-code fragility curves.
constexpr double kSlightMedian = 0.05;
constexpr double kModerateMedian = 0.12;
constexpr double kSevereMedian = 0.25;
constexpr double kCollapseMedian = 0.45;

double clamp(double value, double low, double high) {
    return std::max(low, std::min(value, high));
}

double exceedanceProbability(double pga_g, double median_g) {
    const double z = std::log(pga_g / median_g) / kLognormalSigma;
    return clamp(0.5 * std::erfc(-z / kSqrtTwo), 0.0, 1.0);
}

DamageDistribution forVulnerability(double pga_g, double vulnerability) {
    const double median_shift = std::exp((0.5 - vulnerability) * 0.9);
    const double slight = exceedanceProbability(pga_g, kSlightMedian * median_shift);
    const double moderate = exceedanceProbability(pga_g, kModerateMedian * median_shift);
    const double severe = exceedanceProbability(pga_g, kSevereMedian * median_shift);
    const double collapse = exceedanceProbability(pga_g, kCollapseMedian * median_shift);

    DamageDistribution result;
    result.no_damage = 1.0 - slight;
    result.slight = slight - moderate;
    result.moderate = moderate - severe;
    result.severe = severe - collapse;
    result.collapse = collapse;
    return result;
}

DamageDistribution blend(const DamageDistribution& strong,
                         const DamageDistribution& vulnerable,
                         double vulnerable_fraction) {
    const double strong_fraction = 1.0 - vulnerable_fraction;
    DamageDistribution result;
    result.no_damage = strong.no_damage * strong_fraction + vulnerable.no_damage * vulnerable_fraction;
    result.slight = strong.slight * strong_fraction + vulnerable.slight * vulnerable_fraction;
    result.moderate = strong.moderate * strong_fraction + vulnerable.moderate * vulnerable_fraction;
    result.severe = strong.severe * strong_fraction + vulnerable.severe * vulnerable_fraction;
    result.collapse = strong.collapse * strong_fraction + vulnerable.collapse * vulnerable_fraction;
    return result;
}

bool isValidUtf8(const std::string& value) {
    std::size_t index = 0;
    while (index < value.size()) {
        const auto lead = static_cast<unsigned char>(value[index]);
        if (lead <= 0x7F) {
            if (lead < 0x20 || lead == 0x7F) {
                return false;
            }
            ++index;
            continue;
        }

        std::size_t length = 0;
        unsigned char second_min = 0x80;
        unsigned char second_max = 0xBF;
        if (lead >= 0xC2 && lead <= 0xDF) {
            length = 2;
        } else if (lead >= 0xE0 && lead <= 0xEF) {
            length = 3;
            if (lead == 0xE0) second_min = 0xA0;
            if (lead == 0xED) second_max = 0x9F;
        } else if (lead >= 0xF0 && lead <= 0xF4) {
            length = 4;
            if (lead == 0xF0) second_min = 0x90;
            if (lead == 0xF4) second_max = 0x8F;
        } else {
            return false;
        }

        if (index + length > value.size()) {
            return false;
        }
        const auto second = static_cast<unsigned char>(value[index + 1]);
        if (second < second_min || second > second_max) {
            return false;
        }
        for (std::size_t offset = 2; offset < length; ++offset) {
            const auto continuation = static_cast<unsigned char>(value[index + offset]);
            if (continuation < 0x80 || continuation > 0xBF) {
                return false;
            }
        }
        index += length;
    }
    return true;
}

std::string jsonEscape(const std::string& value) {
    std::ostringstream escaped;
    for (const unsigned char character : value) {
        switch (character) {
            case '"': escaped << "\\\""; break;
            case '\\': escaped << "\\\\"; break;
            case '\b': escaped << "\\b"; break;
            case '\f': escaped << "\\f"; break;
            case '\n': escaped << "\\n"; break;
            case '\r': escaped << "\\r"; break;
            case '\t': escaped << "\\t"; break;
            default:
                if (character < 0x20) {
                    constexpr char digits[] = "0123456789abcdef";
                    escaped << "\\u00" << digits[(character >> 4) & 0x0f]
                            << digits[character & 0x0f];
                } else {
                    escaped << static_cast<char>(character);
                }
        }
    }
    return escaped.str();
}

}  // namespace

void validateScenario(const Scenario& scenario) {
    if (scenario.name.empty() || scenario.name.size() > 120) {
        throw std::invalid_argument("scenario_name must contain 1 to 120 UTF-8 bytes");
    }
    if (!isValidUtf8(scenario.name)) {
        throw std::invalid_argument("scenario_name must be valid UTF-8 without control characters");
    }
    if (!std::isfinite(scenario.magnitude) || scenario.magnitude < 3.0 || scenario.magnitude > 9.5) {
        throw std::invalid_argument("magnitude must be between 3.0 and 9.5");
    }
    if (!std::isfinite(scenario.depth_km) || scenario.depth_km < 0.0 || scenario.depth_km > 700.0) {
        throw std::invalid_argument("depth_km must be between 0 and 700");
    }
    if (!std::isfinite(scenario.distance_km) || scenario.distance_km < 0.0 || scenario.distance_km > 1000.0) {
        throw std::invalid_argument("distance_km must be between 0 and 1000");
    }
    if (scenario.population > 100000000ULL) {
        throw std::invalid_argument("population must not exceed 100000000");
    }
    if (scenario.building_count == 0 || scenario.building_count > 10000000ULL) {
        throw std::invalid_argument("building_count must be between 1 and 10000000");
    }
    const auto validateFraction = [](double value, const std::string& field) {
        if (!std::isfinite(value) || value < 0.0 || value > 1.0) {
            throw std::invalid_argument(field + " must be between 0 and 1");
        }
    };
    validateFraction(scenario.vulnerable_building_fraction, "vulnerable_building_fraction");
    validateFraction(scenario.preparedness_index, "preparedness_index");
    validateFraction(scenario.response_capacity_index, "response_capacity_index");
    validateFraction(scenario.occupancy_rate, "occupancy_rate");
    validateFraction(scenario.critical_facility_fraction, "critical_facility_fraction");
    if (!std::isfinite(scenario.site_amplification) ||
        scenario.site_amplification < 0.5 || scenario.site_amplification > 3.0) {
        throw std::invalid_argument("site_amplification must be between 0.5 and 3.0");
    }
}

Results simulate(const Scenario& scenario) {
    validateScenario(scenario);

    // Screening attenuation relation; the output is a scenario proxy, not a GMPE.
    const double effective_distance_km = std::max(
        1.0, std::hypot(scenario.distance_km, scenario.depth_km));
    const double log10_pga = -2.5 + 0.5 * scenario.magnitude -
                             std::log10(effective_distance_km) -
                             0.002 * effective_distance_km +
                             std::log10(scenario.site_amplification);
    const double pga_g = clamp(std::pow(10.0, log10_pga), 0.001, 2.0);

    const auto stronger_stock = forVulnerability(pga_g, 0.25);
    const auto vulnerable_stock = forVulnerability(pga_g, 0.80);
    Results results;
    results.peak_ground_acceleration_g = pga_g;
    results.damage = blend(stronger_stock, vulnerable_stock,
                           scenario.vulnerable_building_fraction);

    const double building_total = static_cast<double>(scenario.building_count);
    const double population_total = static_cast<double>(scenario.population);
    const double damaged_fraction = 1.0 - results.damage.no_damage;
    const double severe_or_worse = results.damage.severe + results.damage.collapse;

    results.expected_damaged_buildings = building_total * damaged_fraction;
    results.expected_severe_or_collapsed_buildings = building_total * severe_or_worse;
    results.expected_critical_facilities_severe_or_worse =
        building_total * scenario.critical_facility_fraction * severe_or_worse;

    const double occupancy_weight = 0.15 * results.damage.slight +
                                    0.40 * results.damage.moderate +
                                    0.80 * results.damage.severe +
                                    results.damage.collapse;
    results.weighted_occupant_exposure_indicator = std::min(
        population_total, population_total * scenario.occupancy_rate * occupancy_weight);

    const double structural_index = 0.05 * results.damage.slight +
                                    0.25 * results.damage.moderate +
                                    0.65 * results.damage.severe +
                                    results.damage.collapse;
    results.structural_damage_index_percent = 100.0 * clamp(structural_index, 0.0, 1.0);
    const double residual_condition = 1.0 - clamp(structural_index, 0.0, 1.0);
    results.resilience_score = 100.0 * (
        0.30 * scenario.preparedness_index +
        0.30 * scenario.response_capacity_index +
        0.40 * residual_condition);
    results.resilience_score = clamp(results.resilience_score, 0.0, 100.0);
    return results;
}

std::string renderText(const Scenario& scenario, const Results& results) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(2);
    output << "EASE | Earthquake Impact and Resilience Simulation Engine\n";
    output << "Scenario: " << scenario.name << "\n";
    output << "Model: illustrative screening model (not a validated hazard forecast)\n\n";
    output << "INPUTS\n";
    output << "  Magnitude / depth / distance: " << scenario.magnitude << " / "
           << scenario.depth_km << " km / " << scenario.distance_km << " km\n";
    output << "  Population / buildings: " << scenario.population << " / "
           << scenario.building_count << "\n";
    output << "  Vulnerable building share: " << scenario.vulnerable_building_fraction * 100.0 << "%\n\n";
    output << "SIMULATION OUTPUTS\n";
    output << "  Screening PGA: " << results.peak_ground_acceleration_g << " g\n";
    output << "  Expected damaged buildings: " << results.expected_damaged_buildings << "\n";
    output << "  Expected severe/collapsed buildings: " << results.expected_severe_or_collapsed_buildings << "\n";
    output << "  Expected critical facilities severe/collapsed: "
           << results.expected_critical_facilities_severe_or_worse << "\n";
    output << "  Weighted occupant exposure indicator (people-equivalent, not a headcount): "
           << results.weighted_occupant_exposure_indicator << "\n";
    output << "  Structural damage index: " << results.structural_damage_index_percent << "%\n";
    output << "  Scenario resilience score: " << results.resilience_score << " / 100\n\n";
    output << "DAMAGE DISTRIBUTION (% of building stock)\n";
    output << "  No damage: " << results.damage.no_damage * 100.0 << "%\n";
    output << "  Slight: " << results.damage.slight * 100.0 << "%\n";
    output << "  Moderate: " << results.damage.moderate * 100.0 << "%\n";
    output << "  Severe: " << results.damage.severe * 100.0 << "%\n";
    output << "  Collapse: " << results.damage.collapse * 100.0 << "%\n\n";
    output << "LIMITATION: Outputs are illustrative planning indicators. They are not casualty, loss, "
              "building-safety, evacuation, or emergency-response predictions.\n";
    return output.str();
}

std::string renderJson(const Scenario& scenario, const Results& results) {
    std::ostringstream output;
    output << std::fixed << std::setprecision(6);
    output << "{\n";
    output << "  \"model\": \"EASE illustrative screening model v1.0.0\",\n";
    output << "  \"scenario_name\": \"" << jsonEscape(scenario.name) << "\",\n";
    output << "  \"inputs\": {\n";
    output << "    \"magnitude\": " << scenario.magnitude << ",\n";
    output << "    \"depth_km\": " << scenario.depth_km << ",\n";
    output << "    \"distance_km\": " << scenario.distance_km << ",\n";
    output << "    \"population\": " << scenario.population << ",\n";
    output << "    \"building_count\": " << scenario.building_count << ",\n";
    output << "    \"vulnerable_building_fraction\": " << scenario.vulnerable_building_fraction << ",\n";
    output << "    \"site_amplification\": " << scenario.site_amplification << ",\n";
    output << "    \"preparedness_index\": " << scenario.preparedness_index << ",\n";
    output << "    \"response_capacity_index\": " << scenario.response_capacity_index << ",\n";
    output << "    \"occupancy_rate\": " << scenario.occupancy_rate << ",\n";
    output << "    \"critical_facility_fraction\": " << scenario.critical_facility_fraction << "\n";
    output << "  },\n";
    output << "  \"model_assumptions\": {\n";
    output << "    \"pga_equation\": \"log10(PGA_g) = -2.5 + 0.5*M - log10(R_km) - 0.002*R_km + log10(site_amplification)\",\n";
    output << "    \"effective_distance_km\": \"max(1, sqrt(depth_km^2 + distance_km^2))\",\n";
    output << "    \"pga_proxy_bounds_g\": [0.001, 2.0],\n";
    output << "    \"fragility_lognormal_sigma\": 0.60,\n";
    output << "    \"median_pga_thresholds_g\": {\n";
    output << "      \"slight\": 0.05, \"moderate\": 0.12, \"severe\": 0.25, \"collapse\": 0.45\n";
    output << "    },\n";
    output << "    \"vulnerability_profile_parameters\": {\"strong_stock\": 0.25, \"vulnerable_stock\": 0.80},\n";
    output << "    \"vulnerability_median_shift\": \"exp((0.5 - vulnerability_parameter) * 0.9)\",\n";
    output << "    \"occupant_exposure_damage_weights\": {\"slight\": 0.15, \"moderate\": 0.40, \"severe\": 0.80, \"collapse\": 1.0},\n";
    output << "    \"occupant_exposure_indicator\": \"population * occupancy_rate * weighted damage-state share; not a headcount or casualty estimate\",\n";
    output << "    \"structural_damage_index_weights\": {\"slight\": 0.05, \"moderate\": 0.25, \"severe\": 0.65, \"collapse\": 1.0},\n";
    output << "    \"resilience_score_weights\": {\"preparedness\": 0.30, \"response_capacity\": 0.30, \"remaining_structural_condition\": 0.40}\n";
    output << "  },\n";
    output << "  \"results\": {\n";
    output << "    \"peak_ground_acceleration_g\": " << results.peak_ground_acceleration_g << ",\n";
    output << "    \"damage_distribution_percent\": {\n";
    output << "      \"no_damage\": " << results.damage.no_damage * 100.0 << ",\n";
    output << "      \"slight\": " << results.damage.slight * 100.0 << ",\n";
    output << "      \"moderate\": " << results.damage.moderate * 100.0 << ",\n";
    output << "      \"severe\": " << results.damage.severe * 100.0 << ",\n";
    output << "      \"collapse\": " << results.damage.collapse * 100.0 << "\n";
    output << "    },\n";
    output << "    \"expected_damaged_buildings\": " << results.expected_damaged_buildings << ",\n";
    output << "    \"expected_buildings_by_damage_state\": {\n";
    output << "      \"no_damage\": " << scenario.building_count * results.damage.no_damage << ",\n";
    output << "      \"slight\": " << scenario.building_count * results.damage.slight << ",\n";
    output << "      \"moderate\": " << scenario.building_count * results.damage.moderate << ",\n";
    output << "      \"severe\": " << scenario.building_count * results.damage.severe << ",\n";
    output << "      \"collapse\": " << scenario.building_count * results.damage.collapse << "\n";
    output << "    },\n";
    output << "    \"expected_severe_or_collapsed_buildings\": " << results.expected_severe_or_collapsed_buildings << ",\n";
    output << "    \"expected_critical_facilities_severe_or_worse\": "
           << results.expected_critical_facilities_severe_or_worse << ",\n";
    output << "    \"weighted_occupant_exposure_indicator_people_equivalent\": "
           << results.weighted_occupant_exposure_indicator << ",\n";
    output << "    \"structural_damage_index_percent\": "
           << results.structural_damage_index_percent << ",\n";
    output << "    \"resilience_score_0_to_100\": " << results.resilience_score << "\n";
    output << "  },\n";
    output << "  \"disclaimer\": \"Illustrative scenario indicators only; not validated for real-world "
              "hazard, casualty, loss, structural safety, evacuation, or emergency decisions.\"\n";
    output << "}\n";
    return output.str();
}

}  // namespace ease
