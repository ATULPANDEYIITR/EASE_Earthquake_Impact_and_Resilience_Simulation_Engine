#include "ease/scenario.hpp"
#include "ease/sensitivity.hpp"
#include "ease/simulation.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>

namespace {

struct Options {
    std::string input_path;
    std::string output_path;
    std::string format = "text";
    std::map<std::string, std::string> overrides;
    std::string sensitivity_parameter;
    std::string sensitivity_from;
    std::string sensitivity_to;
    std::string sensitivity_steps;
    bool format_explicit = false;
};

void printUsage(std::ostream& output) {
    output << "EASE - Earthquake Impact and Resilience Simulation Engine\n\n"
           << "Usage: ease [--input FILE] [--format text|json] [--output FILE] [options]\n\n"
           << "Options (command-line values override scenario-file values):\n"
           << "  --input FILE              Read a key=value scenario file\n"
           << "  --output FILE             Write results to a file instead of stdout\n"
           << "  --format FORMAT           Output format: text (default) or json\n"
           << "  --sensitivity PARAM       Sweep one numeric parameter and write CSV\n"
           << "  --from VALUE              First value in a sensitivity sweep\n"
           << "  --to VALUE                Last value in a sensitivity sweep\n"
           << "  --steps COUNT             Number of sweep points, 2 to 101\n"
           << "  --magnitude VALUE         Moment magnitude, 3.0 to 9.5\n"
           << "  --depth-km VALUE          Hypocentral depth, 0 to 700 km\n"
           << "  --distance-km VALUE       Source-to-site distance, 0 to 1000 km\n"
           << "  --population INTEGER      Exposed population, 0 to 100000000\n"
           << "  --buildings INTEGER       Building count, 1 to 10000000\n"
           << "  --vulnerable-fraction V   Vulnerable building share, 0 to 1\n"
           << "  --site-amplification V    Site multiplier, 0.5 to 3\n"
           << "  --preparedness V          Preparedness index, 0 to 1\n"
           << "  --response-capacity V     Response capacity index, 0 to 1\n"
           << "  --occupancy-rate V        Occupancy assumption, 0 to 1\n"
           << "  --critical-facility-fraction V  Critical facility share, 0 to 1\n"
           << "  --help                    Show this help\n"
           << "  --version                 Show version\n\n"
           << "Scenario files use one key=value entry per line. Lines beginning with # are comments.\n";
}

Options parseArguments(int argc, char* argv[]) {
    Options options;
    const std::map<std::string, std::string> value_options = {
        {"--magnitude", "magnitude"}, {"--depth-km", "depth_km"},
        {"--distance-km", "distance_km"}, {"--population", "population"},
        {"--buildings", "building_count"},
        {"--vulnerable-fraction", "vulnerable_building_fraction"},
        {"--site-amplification", "site_amplification"},
        {"--preparedness", "preparedness_index"},
        {"--response-capacity", "response_capacity_index"},
        {"--occupancy-rate", "occupancy_rate"},
        {"--critical-facility-fraction", "critical_facility_fraction"}
    };

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];
        if (argument == "--help" || argument == "-h") {
            printUsage(std::cout);
            std::exit(0);
        }
        if (argument == "--version") {
            std::cout << "EASE 1.0.0\n";
            std::exit(0);
        }
        if (argument == "--input" || argument == "--output" || argument == "--format" ||
            argument == "--sensitivity" || argument == "--from" || argument == "--to" ||
            argument == "--steps" || value_options.count(argument) != 0U) {
            if (index + 1 >= argc) {
                throw std::invalid_argument("missing value after " + argument);
            }
            const std::string value = argv[++index];
            if (value.empty()) {
                throw std::invalid_argument("empty value after " + argument);
            }
            if (argument == "--input") {
                options.input_path = value;
            } else if (argument == "--output") {
                options.output_path = value;
            } else if (argument == "--format") {
                options.format = value;
                options.format_explicit = true;
            } else if (argument == "--sensitivity") {
                options.sensitivity_parameter = value;
            } else if (argument == "--from") {
                options.sensitivity_from = value;
            } else if (argument == "--to") {
                options.sensitivity_to = value;
            } else if (argument == "--steps") {
                options.sensitivity_steps = value;
            } else {
                options.overrides[value_options.at(argument)] = value;
            }
            continue;
        }
        throw std::invalid_argument("unknown option: " + argument);
    }

    if (options.format != "text" && options.format != "json") {
        throw std::invalid_argument("format must be 'text' or 'json'");
    }
    const bool has_sensitivity = !options.sensitivity_parameter.empty();
    const bool has_sensitivity_bounds = !options.sensitivity_from.empty() ||
                                        !options.sensitivity_to.empty() ||
                                        !options.sensitivity_steps.empty();
    if (has_sensitivity) {
        if (options.sensitivity_from.empty() || options.sensitivity_to.empty() ||
            options.sensitivity_steps.empty()) {
            throw std::invalid_argument("--sensitivity requires --from, --to, and --steps");
        }
        if (options.format_explicit) {
            throw std::invalid_argument("--format cannot be combined with --sensitivity; sensitivity output is CSV");
        }
    } else if (has_sensitivity_bounds) {
        throw std::invalid_argument("--from, --to, and --steps require --sensitivity");
    }
    return options;
}

double parseDouble(const std::string& value, const std::string& field) {
    if (value.empty() || value.find_first_of(" \t\r\n") != std::string::npos) {
        throw std::invalid_argument("invalid numeric value for " + field);
    }
    std::size_t consumed = 0;
    try {
        const double parsed = std::stod(value, &consumed);
        if (consumed != value.size() || !std::isfinite(parsed)) {
            throw std::invalid_argument("invalid");
        }
        return parsed;
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid numeric value for " + field);
    }
}

std::uint64_t parseUnsigned(const std::string& value, const std::string& field) {
    if (value.empty() || !std::all_of(value.begin(), value.end(), [](char character) {
            return character >= '0' && character <= '9';
        })) {
        throw std::invalid_argument("invalid non-negative integer for " + field);
    }
    std::size_t consumed = 0;
    try {
        const auto parsed = std::stoull(value, &consumed);
        if (consumed != value.size()) {
            throw std::invalid_argument("invalid");
        }
        return static_cast<std::uint64_t>(parsed);
    } catch (const std::exception&) {
        throw std::invalid_argument("invalid non-negative integer for " + field);
    }
}

void applyOverrides(ease::Scenario& scenario,
                    const std::map<std::string, std::string>& overrides) {
    for (const auto& entry : overrides) {
        const auto& key = entry.first;
        const auto& value = entry.second;
        if (key == "population") {
            scenario.population = parseUnsigned(value, key);
        } else if (key == "building_count") {
            scenario.building_count = parseUnsigned(value, key);
        } else if (key == "magnitude") {
            scenario.magnitude = parseDouble(value, key);
        } else if (key == "depth_km") {
            scenario.depth_km = parseDouble(value, key);
        } else if (key == "distance_km") {
            scenario.distance_km = parseDouble(value, key);
        } else if (key == "vulnerable_building_fraction") {
            scenario.vulnerable_building_fraction = parseDouble(value, key);
        } else if (key == "site_amplification") {
            scenario.site_amplification = parseDouble(value, key);
        } else if (key == "preparedness_index") {
            scenario.preparedness_index = parseDouble(value, key);
        } else if (key == "response_capacity_index") {
            scenario.response_capacity_index = parseDouble(value, key);
        } else if (key == "occupancy_rate") {
            scenario.occupancy_rate = parseDouble(value, key);
        } else if (key == "critical_facility_fraction") {
            scenario.critical_facility_fraction = parseDouble(value, key);
        }
    }
}

}  // namespace

int main(int argc, char* argv[]) {
    try {
        const Options options = parseArguments(argc, argv);
        if (!options.input_path.empty() && !options.output_path.empty()) {
            std::error_code input_error;
            std::error_code output_error;
            const auto input_path = std::filesystem::weakly_canonical(options.input_path, input_error);
            const auto output_path = std::filesystem::weakly_canonical(options.output_path, output_error);
            std::error_code equivalent_error;
            const bool same_file = std::filesystem::equivalent(
                options.input_path, options.output_path, equivalent_error);
            if (same_file || (!input_error && !output_error && input_path == output_path)) {
                throw std::invalid_argument("output path must not overwrite the input scenario file");
            }
        }
        ease::Scenario scenario;
        if (!options.input_path.empty()) {
            std::ifstream input(options.input_path);
            if (!input) {
                throw std::runtime_error("could not open scenario file: " + options.input_path);
            }
            scenario = ease::loadScenario(input, options.input_path);
        }
        applyOverrides(scenario, options.overrides);
        ease::validateScenario(scenario);
        std::string rendered;
        if (!options.sensitivity_parameter.empty()) {
            const std::uint64_t steps = parseUnsigned(options.sensitivity_steps, "steps");
            if (steps < 2 || steps > 101) {
                throw std::invalid_argument("sensitivity steps must be between 2 and 101");
            }
            const auto points = ease::runSensitivity(
                scenario, options.sensitivity_parameter,
                parseDouble(options.sensitivity_from, "from"),
                parseDouble(options.sensitivity_to, "to"),
                static_cast<std::size_t>(steps));
            rendered = ease::renderSensitivityCsv(
                scenario, options.sensitivity_parameter, points);
        } else {
            const auto results = ease::simulate(scenario);
            rendered = options.format == "json"
                ? ease::renderJson(scenario, results)
                : ease::renderText(scenario, results);
        }

        if (options.output_path.empty()) {
            std::cout << rendered;
        } else {
            std::ofstream output(options.output_path, std::ios::out | std::ios::trunc);
            if (!output) {
                throw std::runtime_error("could not open output file: " + options.output_path);
            }
            output << rendered;
            if (!output) {
                throw std::runtime_error("failed while writing output file: " + options.output_path);
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\nTry 'ease --help' for usage.\n";
        return 2;
    }
}
