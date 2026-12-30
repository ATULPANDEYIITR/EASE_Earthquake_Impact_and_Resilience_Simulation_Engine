#pragma once

#include "ease/simulation.hpp"

#include <cstddef>
#include <string>
#include <vector>

namespace ease {

struct SensitivityPoint {
    double parameter_value = 0.0;
    Results results;
};

// Runs a deterministic, one-variable sweep. The base scenario is never modified.
// Supported parameters are numeric scenario fields with documented validation bounds.
std::vector<SensitivityPoint> runSensitivity(
    const Scenario& scenario,
    const std::string& parameter,
    double start_value,
    double end_value,
    std::size_t steps);

// Renders sweep results as CSV. Text fields are escaped and formula-like scenario names
// are prefixed to avoid spreadsheet formula execution when opened interactively.
std::string renderSensitivityCsv(
    const Scenario& scenario,
    const std::string& parameter,
    const std::vector<SensitivityPoint>& points);

}  // namespace ease
