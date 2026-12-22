# EASE: Earthquake Impact and Resilience Simulation Engine

EASE is a dependency-free C++17 command-line application for exploring how earthquake scenario assumptions can affect indicative building-damage distributions and a simple preparedness/resilience score. It is intended for learning, sensitivity analysis, and early planning discussions. It is **not** a validated seismic hazard model, engineering assessment, loss model, casualty estimator, or emergency-response system.

## Features

- Scenario inputs for earthquake magnitude, depth, source-to-site distance, population, building stock, site amplification, and resilience assumptions.
- A transparent screening attenuation equation and illustrative lognormal building fragility curves.
- Separate damage estimates for a stronger-stock group and a vulnerable-stock group.
- Building-damage distribution, expected damaged and severe/collapsed building counts, a planning indicator for occupants in affected buildings, a structural damage index, and a comparative resilience score.
- Strict scenario-file and command-line validation, text or JSON output, and file output.
- CMake build, CTest unit and CLI integration tests, and cross-platform CI.
- No runtime network access, external services, API keys, or third-party libraries.

## Requirements

- CMake 3.20 or later.
- A C++17 compiler (GCC 9+, Clang 10+, or a recent MSVC toolchain are suitable).
- Python 3.8+ is optional and is used only for CLI integration tests. The C++ application itself does not require Python.

## Build

From the repository root:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The executable is build/ease on Linux/macOS and build/Release/ease.exe with a typical multi-configuration Visual Studio generator. CMake may place the executable in a different configuration directory depending on the selected generator.

## Run

Run the default illustrative scenario:

```bash
./build/ease
```

Run the included synthetic example:

```bash
./build/ease --input examples/illustrative_urban.scenario
```

Produce machine-readable JSON:

```bash
./build/ease --input examples/illustrative_urban.scenario --format json
```

Override scenario-file values from the command line and save output:

```bash
./build/ease --input examples/illustrative_urban.scenario \
  --magnitude 7.0 --preparedness 0.8 --format json --output results/scenario.json
```

The output directory must already exist. Use ease --help for the full option list and ease --version for the application version.

## Scenario configuration

Scenario files are UTF-8 plain-text files with one key = value entry per line. Blank lines and lines beginning with # are ignored. Unknown keys, duplicate keys, malformed values, non-finite numbers, and out-of-range values are rejected. Command-line parameters override values loaded from a scenario file.

| Key | Meaning | Allowed range |
|---|---|---:|
| scenario_name | Human-readable scenario label | 1–120 characters |
| magnitude | Earthquake magnitude | 3.0–9.5 |
| depth_km | Hypocentral depth | 0–700 km |
| distance_km | Source-to-site distance | 0–1000 km |
| population | Population represented by the scenario | 0–100,000,000 |
| building_count | Number of buildings represented | 1–10,000,000 |
| vulnerable_building_fraction | Share of buildings assigned to the vulnerable-stock group | 0–1 |
| site_amplification | Simplified site multiplier | 0.5–3.0 |
| preparedness_index | Preparedness assumption | 0–1 |
| response_capacity_index | Response-capacity assumption | 0–1 |
| occupancy_rate | Fraction of the population assumed present in buildings | 0–1 |
| critical_facility_fraction | Share of buildings treated as critical facilities for a screening count | 0–1 |

All fractions and indices are unitless. The included example is synthetic and must not be interpreted as a real district or city assessment.

## Model and interpretation

The engine first calculates a simplified screening peak ground acceleration (PGA) proxy. Effective distance is max(1 km, sqrt(depth² + distance²)), followed by an illustrative log-space attenuation expression and a site multiplier. PGA is bounded for numerical stability. The engine then applies illustrative lognormal exceedance curves with fixed median PGA thresholds for slight, moderate, severe, and collapse states. The user-supplied vulnerable-building fraction blends two assumed building-stock profiles.

The structural damage index is a weighted summary of the damage-state distribution. The resilience score combines the preparedness index, response-capacity index, and the complement of that structural damage index. It is a comparative scenario score, not a measured resilience standard.

**Important limitations:** the attenuation expression is not a published or locally calibrated ground-motion prediction equation. The fragility thresholds and vulnerability shifts are teaching assumptions, not code-based or empirically fitted building curves. The model does not represent fault geometry, rupture directivity, basin effects, liquefaction, landslides, tsunami, cascading lifeline failures, building-by-building inventories, time-of-day population, or uncertainty in source parameters. The occupant figure is an exposure/planning indicator only; it does not estimate fatalities, injuries, displacement, shelter demand, or habitability. Results must not be used to declare buildings safe, size emergency operations, or replace official hazard products and qualified engineering analysis.

For any real event or operational decision, use authoritative earthquake information, verified local inventories, validated regional hazard and vulnerability models, and qualified emergency-management and engineering review.

## Tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

The C++ unit suite verifies probability normalization, monotonic response to magnitude and vulnerability, resilience-index behavior, validation, and scenario parsing. When Python 3 is available, CTest also runs CLI integration tests for JSON validity, scenario overrides, invalid input handling, unknown arguments, JSON escaping, overwrite protection, and output-file writing.

## Architecture

- main.cpp: argument parsing, scenario loading, overrides, and output selection.
- include/ease/: public scenario and simulation interfaces.
- src/scenario.cpp: strict key/value scenario parser.
- src/simulation.cpp: screening ground-motion proxy, fragility blending, indices, and text/JSON serialization.
- tests/: C++ unit tests and Python standard-library CLI integration tests.
- examples/: synthetic scenario input.
- .github/workflows/ci.yml: Linux and Windows build/test workflow.

## Deployment

EASE is a local command-line tool and has no server component or external service dependency. Build the release executable using the commands above, copy the executable to the target machine, and distribute the scenario files separately. Use a compiler/runtime supported by the target platform. No secrets or environment variables are required. For repeatable deployments, build from a tagged source revision in a clean environment and retain the compiler and CMake versions with the results.

## Troubleshooting

- **CMake is too old:** install CMake 3.20 or later and rerun configuration.
- **No C++ compiler is found:** install a C++17-capable compiler and ensure it is available on PATH.
- **CLI integration test is missing:** install Python 3 and rerun CMake configuration; Python is optional for application use.
- **Scenario file rejected:** check spelling, duplicate keys, numeric formatting, and the allowed ranges in the table above. Use key = value syntax.
- **Output file cannot be written:** ensure the parent directory exists and that the current user has write permission.
- **Unexpectedly extreme estimates:** inspect the magnitude, distance, depth, site multiplier, and vulnerability assumptions. The model is a simplified screening exercise, not a calibrated forecast.

## Security

Do not place sensitive personal or infrastructure data in public scenario files. Report suspected vulnerabilities through the private reporting process described in SECURITY.md.
