#include "ease/scenario.hpp"
#include "ease/simulation.hpp"

#include <cmath>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testDamageDistributionSumsToOne() {
    ease::Scenario scenario;
    const auto result = ease::simulate(scenario);
    const double total = result.damage.no_damage + result.damage.slight +
                         result.damage.moderate + result.damage.severe +
                         result.damage.collapse;
    require(std::abs(total - 1.0) < 1e-9, "damage distribution must sum to one");
    require(result.peak_ground_acceleration_g >= 0.001 &&
            result.peak_ground_acceleration_g <= 2.0, "PGA must stay within model bounds");
}

void testMagnitudeIncreasesImpact() {
    ease::Scenario low;
    low.magnitude = 5.0;
    ease::Scenario high = low;
    high.magnitude = 7.0;
    const auto low_result = ease::simulate(low);
    const auto high_result = ease::simulate(high);
    require(high_result.peak_ground_acceleration_g > low_result.peak_ground_acceleration_g,
            "higher magnitude should increase screening PGA");
    require(high_result.expected_damaged_buildings > low_result.expected_damaged_buildings,
            "higher magnitude should increase expected damage");
}

void testVulnerabilityIncreasesDamage() {
    ease::Scenario robust;
    robust.vulnerable_building_fraction = 0.0;
    ease::Scenario vulnerable = robust;
    vulnerable.vulnerable_building_fraction = 1.0;
    const auto robust_result = ease::simulate(robust);
    const auto vulnerable_result = ease::simulate(vulnerable);
    require(vulnerable_result.expected_damaged_buildings > robust_result.expected_damaged_buildings,
            "more vulnerable stock should increase expected damage");
}

void testPreparednessChangesResilienceNotStructuralDamage() {
    ease::Scenario lower;
    lower.preparedness_index = 0.1;
    ease::Scenario higher = lower;
    higher.preparedness_index = 0.9;
    const auto lower_result = ease::simulate(lower);
    const auto higher_result = ease::simulate(higher);
    require(higher_result.resilience_score > lower_result.resilience_score,
            "higher preparedness should improve the resilience score");
    require(std::abs(higher_result.structural_damage_index_percent -
                     lower_result.structural_damage_index_percent) < 1e-12,
            "preparedness must not change structural fragility results");
}

void testDistanceReducesScreeningPga() {
    ease::Scenario near;
    near.distance_km = 0.0;
    ease::Scenario far = near;
    far.distance_km = 100.0;
    require(ease::simulate(near).peak_ground_acceleration_g >
            ease::simulate(far).peak_ground_acceleration_g,
            "greater distance should reduce screening PGA");
}

void testZeroPopulationProducesZeroOccupantIndicator() {
    ease::Scenario scenario;
    scenario.population = 0;
    const auto result = ease::simulate(scenario);
    require(result.weighted_occupant_exposure_indicator == 0.0,
            "zero population should produce zero affected-occupant indicator");
}

void testScenarioParsingAndValidation() {
    std::istringstream input(
        "# test scenario\nscenario_name = Test District\nmagnitude = 6.2\n"
        "population = 12500\nbuilding_count = 2500\n");
    const auto scenario = ease::loadScenario(input, "memory.scenario");
    require(scenario.name == "Test District", "scenario name should parse");
    require(scenario.population == 12500, "population should parse");
    require(std::abs(scenario.magnitude - 6.2) < 1e-12, "magnitude should parse");
}

void testInvalidScenarioRejected() {
    ease::Scenario scenario;
    scenario.magnitude = 10.0;
    bool rejected = false;
    try {
        ease::validateScenario(scenario);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "out-of-range magnitude must be rejected");
}


void testExpectedBuildingCountsAreBoundedAndConsistent() {
    ease::Scenario scenario;
    const auto result = ease::simulate(scenario);
    const double damaged = result.expected_damaged_buildings;
    const double severe = result.expected_severe_or_collapsed_buildings;
    require(damaged >= 0.0 && damaged <= static_cast<double>(scenario.building_count),
            "expected damaged buildings must remain within stock size");
    require(severe >= 0.0 && severe <= damaged,
            "severe/collapsed buildings must be a subset of damaged buildings");
    require(result.expected_critical_facilities_severe_or_worse <= severe,
            "critical facilities cannot exceed all severe/collapsed buildings");
    require(result.weighted_occupant_exposure_indicator >= 0.0 &&
            result.weighted_occupant_exposure_indicator <= static_cast<double>(scenario.population),
            "occupant planning indicator must remain within population");
    const double state_total = static_cast<double>(scenario.building_count) *
        (result.damage.no_damage + result.damage.slight + result.damage.moderate +
         result.damage.severe + result.damage.collapse);
    require(std::abs(state_total - static_cast<double>(scenario.building_count)) < 1e-7,
            "expected damage-state counts must sum to total building stock");
}

void testMalformedScenarioNumbersAreRejected() {
    const auto rejected = [](const std::string& input_text) {
        try {
            std::istringstream input(input_text);
            (void)ease::loadScenario(input, "invalid.scenario");
        } catch (const std::exception&) {
            return true;
        }
        return false;
    };
    require(rejected("magnitude = NaN\n"), "NaN must be rejected");
    require(rejected("population = -1\n"), "negative population must be rejected");
    require(rejected("population = 1.5\n"), "fractional population must be rejected");
    require(rejected("population = 18446744073709551616\n"),
            "overflowing population must be rejected");
    require(rejected("magnitude = 6 .5\n"), "malformed numeric whitespace must be rejected");
}

void testOversizedScenarioLineIsRejected() {
    std::string input_text = "scenario_name = ";
    input_text.append(5000, 'A');
    input_text.push_back('\n');
    bool rejected = false;
    try {
        std::istringstream input(input_text);
        (void)ease::loadScenario(input, "large.scenario");
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "scenario lines above 4096 bytes must be rejected");
}


void testUtf8ScenarioNamesAndBomHandling() {
    const std::string unicode_name = u8"\u092D\u0942\u0915\u092E\u094D\u092A \u092A\u0930\u0940\u0915\u094D\u0937\u0923";
    std::istringstream valid(std::string("\xEF\xBB\xBF") +
                             "scenario_name = " + unicode_name + "\n");
    const auto scenario = ease::loadScenario(valid, "utf8.scenario");
    require(scenario.name == unicode_name, "UTF-8 BOM and Unicode scenario name should parse");

    std::string invalid_text = "scenario_name = Invalid ";
    invalid_text.push_back(static_cast<char>(0xFF));
    invalid_text.push_back('\n');
    bool rejected = false;
    try {
        std::istringstream invalid(invalid_text);
        (void)ease::loadScenario(invalid, "invalid-utf8.scenario");
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "malformed UTF-8 scenario name must be rejected");

    ease::Scenario control;
    control.name = "Bad\nName";
    rejected = false;
    try {
        ease::validateScenario(control);
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, "control characters in scenario names must be rejected");
}

void testScenarioFileTotalSizeIsBounded() {
    std::string exact_limit;
    for (int index = 0; index < 16; ++index) {
        exact_limit.append(4095, ' ');
        exact_limit.push_back('\n');
    }
    std::istringstream exact_input(exact_limit);
    (void)ease::loadScenario(exact_input, "exact-limit.scenario");

    std::string oversized;
    for (int index = 0; index < 17; ++index) {
        oversized.append(4095, ' ');
        oversized.push_back('\n');
    }
    bool rejected = false;
    try {
        std::istringstream input(oversized);
        (void)ease::loadScenario(input, "oversized.scenario");
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    require(rejected, "scenario files above 65536 bytes must be rejected");
}

void testUnknownAndDuplicateScenarioKeysRejected() {
    bool unknown_rejected = false;
    try {
        std::istringstream unknown("unexpected = 1\n");
        (void)ease::loadScenario(unknown, "unknown.scenario");
    } catch (const std::runtime_error&) {
        unknown_rejected = true;
    }
    require(unknown_rejected, "unknown scenario keys must be rejected");

    bool duplicate_rejected = false;
    try {
        std::istringstream duplicate("magnitude = 5\nmagnitude = 6\n");
        (void)ease::loadScenario(duplicate, "duplicate.scenario");
    } catch (const std::runtime_error&) {
        duplicate_rejected = true;
    }
    require(duplicate_rejected, "duplicate scenario keys must be rejected");
}

}  // namespace

int main() {
    try {
        testDamageDistributionSumsToOne();
        testMagnitudeIncreasesImpact();
        testVulnerabilityIncreasesDamage();
        testPreparednessChangesResilienceNotStructuralDamage();
        testDistanceReducesScreeningPga();
        testZeroPopulationProducesZeroOccupantIndicator();
        testScenarioParsingAndValidation();
        testInvalidScenarioRejected();
        testExpectedBuildingCountsAreBoundedAndConsistent();
        testMalformedScenarioNumbersAreRejected();
        testOversizedScenarioLineIsRejected();
        testUtf8ScenarioNamesAndBomHandling();
        testScenarioFileTotalSizeIsBounded();
        testUnknownAndDuplicateScenarioKeysRejected();
        std::cout << "All EASE unit tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILURE: " << error.what() << "\n";
        return 1;
    }
}
