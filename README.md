# EASE: Earthquake Impact and Resilience Simulation Engine

EASE is a dependency-free C++17 command-line application for exploring how earthquake scenario assumptions can affect indicative building-damage distributions and a simple preparedness/resilience score. It is intended for learning, sensitivity analysis, and early planning discussions. It is **not** a validated seismic hazard model, engineering assessment, loss model, casualty estimator, or emergency-response system.

## Features

- Scenario inputs for earthquake magnitude, depth, source-to-site distance, population, building stock, site amplification, and resilience assumptions.
- A transparent screening attenuation equation and illustrative lognormal building fragility curves.
- Separate damage estimates for a stronger-stock group and a vulnerable-stock group.
- Building-damage distribution, expected damaged and severe/collapsed building counts, a planning indicator for occupants in affected buildings, a structural damage index, and a comparative resilience score.
- Strict scenario-file and command-line validation, text or JSON output, and file output.
- Bounded one-variable sensitivity sweeps with spreadsheet-safe CSV export.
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

Run a deterministic sensitivity sweep over one supported scenario assumption:

```bash
ease --input examples/illustrative_urban.scenario \\
  --sensitivity magnitude --from 5.0 --to 7.5 --steps 6 \\
  --output results/magnitude-sweep.csv
```

The command exports one CSV row per sweep point. Sensitivity analysis is described below.

## Scenario configuration

Scenario files are UTF-8 plain-text files with one key = value entry per line. Each line is limited to 4096 bytes and the complete file is limited to 65536 bytes. A UTF-8 byte-order mark at the start of a file is accepted. Scenario names must be valid UTF-8 and contain no control characters; the 120-byte limit applies to the encoded name. Blank lines and lines beginning with # are ignored. Unknown keys, duplicate keys, malformed values, non-finite numbers, and out-of-range values are rejected. Command-line parameters override values loaded from a scenario file.

| Key | Meaning | Allowed range |
|---|---|---:|
| scenario_name | Human-readable scenario label | 1–120 UTF-8 bytes |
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

## Sensitivity analysis

Sensitivity analysis varies one numeric scenario assumption at evenly spaced values while holding every other input fixed. Both endpoints are included. The number of points must be between 2 and 101, and every generated scenario passes the same validation used by a normal simulation. The base scenario is not modified.

```bash
ease --input examples/illustrative_urban.scenario \\
  --sensitivity vulnerable_building_fraction --from 0.1 --to 0.8 --steps 8
```

Supported parameters and allowed ranges:

| Parameter | Allowed range |
|---|---:|
| `magnitude` | 3.0–9.5 |
| `depth_km` | 0–700 |
| `distance_km` | 0–1000 |
| `vulnerable_building_fraction` | 0–1 |
| `site_amplification` | 0.5–3.0 |
| `preparedness_index` | 0–1 |
| `response_capacity_index` | 0–1 |
| `occupancy_rate` | 0–1 |
| `critical_facility_fraction` | 0–1 |

`--sensitivity` requires `--from`, `--to`, and `--steps`. It produces CSV rather than the normal text/JSON report; do not combine it with `--format`. Use `--output FILE` to write the CSV to a file. The parent directory must already exist. CSV output contains the parameter value, screening PGA proxy, expected damage indicators, weighted occupant-exposure indicator, structural-damage index, and comparative resilience score. Spreadsheet-formula-like scenario names are neutralized before export.

A sweep is a deterministic *one-at-a-time sensitivity analysis*, not a probability distribution, uncertainty interval, Monte Carlo simulation, or calibration exercise. It cannot make the underlying illustrative equations suitable for engineering or operational decisions. All model limitations in the next section apply to every sweep row.

## Model and interpretation

The engine first calculates a simplified screening peak ground acceleration (PGA) proxy. Let M be magnitude, D depth in kilometres, X source-to-site distance in kilometres, and S the site multiplier. Effective distance is R = max(1, sqrt(D² + X²)). The illustrative expression is log10(PGA/g) = -2.5 + 0.5M - log10(R) - 0.002R + log10(S), with the PGA proxy bounded to 0.001–2.0 g. This is a project-defined teaching equation, not a published ground-motion prediction equation.

The engine then applies lognormal exceedance curves with logarithmic standard deviation 0.60 and illustrative median PGA thresholds of 0.05 g (slight), 0.12 g (moderate), 0.25 g (severe), and 0.45 g (collapse). Two assumed vulnerability profiles shift these medians by exp((0.5 - v) × 0.9), where v is 0.25 for the stronger-stock group and 0.80 for the vulnerable-stock group. The user-supplied vulnerable-building fraction blends the two distributions. Expected counts by damage state are the resulting probabilities multiplied by building_count. These constants are explicit assumptions for sensitivity demonstrations only.

The JSON report includes expected building counts for each damage state; their sum equals the scenario building count. The severe/collapsed count is labelled as such and is not called an uninhabitable count because habitability requires additional engineering and functional criteria. The occupant output is a weighted people-equivalent exposure indicator, not a headcount, injury estimate, fatality estimate, or estimate of people requiring assistance. Its damage-state weights are included in the JSON model assumptions.

The structural damage index is a weighted summary of the damage-state distribution. The resilience score combines the preparedness index, response-capacity index, and the complement of that structural damage index. It is a comparative scenario score, not a measured resilience standard.

**Important limitations:** the attenuation expression is not a published or locally calibrated ground-motion prediction equation. The fragility thresholds and vulnerability shifts are teaching assumptions, not code-based or empirically fitted building curves. The model does not represent fault geometry, rupture directivity, basin effects, liquefaction, landslides, tsunami, cascading lifeline failures, building-by-building inventories, time-of-day population, or uncertainty in source parameters. The occupant figure is an exposure/planning indicator only; it does not estimate fatalities, injuries, displacement, shelter demand, or habitability. Results must not be used to declare buildings safe, size emergency operations, or replace official hazard products and qualified engineering analysis.

For any real event or operational decision, use authoritative earthquake information, verified local inventories, validated regional hazard and vulnerability models, and qualified emergency-management and engineering review.

## Tests

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure

# Optional GCC/Clang memory and undefined-behaviour checks
cmake -S . -B build-sanitized -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTING=ON -DEASE_ENABLE_SANITIZERS=ON
cmake --build build-sanitized --parallel
ctest --test-dir build-sanitized --output-on-failure
```

The C++ unit suite verifies probability normalization, monotonic response to magnitude and vulnerability, resilience-index behavior, bounded building/occupant counts, malformed UTF-8, bounded scenario input, duplicate/unknown keys, scenario parsing, and sensitivity-sweep ordering, bounds, and CSV escaping. When Python 3 is available, CTest also runs CLI integration tests for JSON validity and model metadata, damage-state count consistency, scenario overrides, negative and non-finite numeric input, help/version output, JSON escaping, overwrite protection, and output-file writing. The CI pipeline also extracts each generated ZIP package and runs the packaged executable's version check.

The GitHub Actions workflow builds, tests, packages, extracts, and runs the ZIP packages for Ubuntu and Windows. It also runs an AddressSanitizer/UndefinedBehaviorSanitizer test job on Ubuntu. Download the latest platform packages from the [GitHub Actions runs](https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/actions/workflows/ci.yml).

## Architecture

- main.cpp: argument parsing, scenario loading, overrides, and output selection.
- include/ease/: public scenario and simulation interfaces.
- src/scenario.cpp: strict key/value scenario parser.
- src/simulation.cpp: screening ground-motion proxy, fragility blending, indices, and text/JSON serialization.
- include/ease/sensitivity.hpp and src/sensitivity.cpp: bounded one-variable sweeps and CSV rendering.
- tests/: C++ unit tests, Python standard-library CLI integration tests, and packaged-binary smoke tests.
- examples/: synthetic scenario input.
- .github/workflows/ci.yml: Ubuntu/Windows build/test/package workflow with sanitizers.
- .github/workflows/release.yml: tag-triggered multi-platform GitHub Release publisher.
- .github/dependabot.yml: weekly GitHub Actions dependency updates; checkout and artifact upload actions are pinned to v7.

## Deployment

EASE is a local command-line tool and has no server component or external service dependency. Build the release executable using the commands above. To create a distributable archive containing the executable and project documentation, run:

```bash
cmake --build build --config Release --target package
```

CPack writes ZIP and TGZ archives in the build directory. Extract the archive on the target machine and run the executable from its bin directory. Distribute scenario files separately. Use a compiler/runtime supported by the target platform. No secrets or environment variables are required. For repeatable deployments, build from a recorded source commit in a clean environment and retain the compiler and CMake versions with the results.

Pushing a version tag matching v* triggers the release workflow. It rebuilds and tests all three platforms, verifies each packaged executable, and publishes the ZIP files as GitHub Release assets using the workflow's built-in token. No manually stored release token is needed.

## Troubleshooting

- **CMake is too old:** install CMake 3.20 or later and rerun configuration.
- **No C++ compiler is found:** install a C++17-capable compiler and ensure it is available on PATH.
- **CLI integration test is missing:** install Python 3 and rerun CMake configuration; Python is optional for application use.
- **Scenario file rejected:** check spelling, duplicate keys, numeric formatting, and the allowed ranges in the table above. Use key = value syntax.
- **Output file cannot be written:** ensure the parent directory exists and that the current user has write permission.
- **Unexpectedly extreme estimates:** inspect the magnitude, distance, depth, site multiplier, and vulnerability assumptions. The model is a simplified screening exercise, not a calibrated forecast.

## Security

Do not place sensitive personal or infrastructure data in public scenario files. Report suspected vulnerabilities through the private reporting process described in SECURITY.md.
