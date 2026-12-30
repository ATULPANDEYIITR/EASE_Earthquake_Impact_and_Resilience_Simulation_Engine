#include "ease/sensitivity.hpp"

#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void require(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

template <typename Function>
void requireInvalid(Function&& function, const std::string& message) {
    bool rejected = false;
    try {
        function();
    } catch (const std::invalid_argument&) {
        rejected = true;
    }
    require(rejected, message);
}

void testMagnitudeSweepIsOrderedAndDoesNotMutateBase() {
    ease::Scenario scenario;
    const double original_magnitude = scenario.magnitude;
    const auto points = ease::runSensitivity(scenario, "magnitude", 5.5, 7.5, 3);

    require(points.size() == 3, "sweep should contain the requested number of points");
    require(points.front().parameter_value == 5.5, "sweep should preserve its start value");
    require(points.back().parameter_value == 7.5, "sweep should preserve its end value");
    require(points[0].results.peak_ground_acceleration_g <
                points[1].results.peak_ground_acceleration_g &&
            points[1].results.peak_ground_acceleration_g <
                points[2].results.peak_ground_acceleration_g,
            "screening PGA should increase with magnitude");
    require(points[0].results.expected_damaged_buildings <
                points[2].results.expected_damaged_buildings,
            "expected damage should increase across this magnitude sweep");
    require(scenario.magnitude == original_magnitude,
            "sensitivity sweep must not mutate the supplied base scenario");
}

void testDescendingSweepPreservesBothEndpoints() {
    ease::Scenario scenario;
    const auto points = ease::runSensitivity(scenario, "distance_km", 100.0, 0.0, 5);
    require(points.size() == 5, "descending sweep should retain all requested points");
    require(points.front().parameter_value == 100.0, "descending sweep start is incorrect");
    require(points.back().parameter_value == 0.0, "descending sweep end is incorrect");
    require(points.front().results.peak_ground_acceleration_g <
                points.back().results.peak_ground_acceleration_g,
            "shorter source-to-site distance should increase the PGA proxy");
}

void testInvalidSweepInputsAreRejected() {
    ease::Scenario scenario;
    requireInvalid(
        [&] { (void)ease::runSensitivity(scenario, "unknown", 0.0, 1.0, 3); },
        "unknown parameter should be rejected");
    requireInvalid(
        [&] { (void)ease::runSensitivity(scenario, "magnitude", 5.0, 9.6, 3); },
        "out-of-range endpoint should be rejected");
    requireInvalid(
        [&] { (void)ease::runSensitivity(scenario, "magnitude", 5.0, 7.0, 1); },
        "a one-point sweep should be rejected");
    requireInvalid(
        [&] { (void)ease::runSensitivity(scenario, "magnitude", 5.0, 7.0, 102); },
        "sweeps above the safety cap should be rejected");
    ease::Scenario invalid_base = scenario;
    invalid_base.magnitude = 10.0;
    requireInvalid(
        [&] { (void)ease::runSensitivity(invalid_base, "distance_km", 0.0, 10.0, 3); },
        "invalid base scenario should be rejected");
}

void testCsvEscapingAndSpreadsheetFormulaProtection() {
    ease::Scenario scenario;
    scenario.name = "=SUM(1,2) \"North\"";
    const auto points = ease::runSensitivity(scenario, "magnitude", 6.0, 6.5, 2);
    const auto csv = ease::renderSensitivityCsv(scenario, "magnitude", points);

    require(csv.find("scenario_name,parameter,parameter_value") == 0,
            "CSV should start with the documented header");
    require(csv.find("\"'=SUM(1,2) \"\"North\"\"\"") != std::string::npos,
            "CSV should quote embedded punctuation and neutralize formula-like names");
    require(csv.find("nan") == std::string::npos && csv.find("inf") == std::string::npos,
            "valid simulation output should not contain non-finite values");
}

}  // namespace

int main() {
    try {
        testMagnitudeSweepIsOrderedAndDoesNotMutateBase();
        testDescendingSweepPreservesBothEndpoints();
        testInvalidSweepInputsAreRejected();
        testCsvEscapingAndSpreadsheetFormulaProtection();
        std::cout << "All EASE sensitivity tests passed.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "TEST FAILURE: " << error.what() << "\n";
        return 1;
    }
}
