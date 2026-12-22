#pragma once

#include <cstdint>
#include <iosfwd>
#include <string>

namespace ease {

struct Scenario {
    std::string name = "Illustrative urban scenario";
    double magnitude = 6.5;
    double depth_km = 10.0;
    double distance_km = 20.0;
    std::uint64_t population = 100000;
    std::uint64_t building_count = 20000;
    double vulnerable_building_fraction = 0.35;
    double site_amplification = 1.0;
    double preparedness_index = 0.55;
    double response_capacity_index = 0.60;
    double occupancy_rate = 0.60;
    double critical_facility_fraction = 0.02;
};

struct DamageDistribution {
    double no_damage = 0.0;
    double slight = 0.0;
    double moderate = 0.0;
    double severe = 0.0;
    double collapse = 0.0;
};

struct Results {
    double peak_ground_acceleration_g = 0.0;
    DamageDistribution damage;
    double expected_damaged_buildings = 0.0;
    double expected_severe_or_collapsed_buildings = 0.0;
    double expected_critical_facilities_severe_or_worse = 0.0;
    double weighted_occupant_exposure_indicator = 0.0;
    double structural_damage_index_percent = 0.0;
    double resilience_score = 0.0;
};

void validateScenario(const Scenario& scenario);
Results simulate(const Scenario& scenario);
std::string renderText(const Scenario& scenario, const Results& results);
std::string renderJson(const Scenario& scenario, const Results& results);

}  // namespace ease
