# Sensitivity analysis

EASE supports deterministic one-at-a-time sensitivity sweeps through the command-line interface. A sweep changes one numeric scenario input over a sequence of evenly spaced values and runs the existing simulator once for each value. All other scenario inputs remain fixed.

## Command

```bash
ease --input examples/illustrative_urban.scenario \
  --sensitivity magnitude --from 5.0 --to 7.5 --steps 6 \
  --output results/magnitude-sweep.csv
```

The first and last rows use the exact `--from` and `--to` values. Intermediate values are linearly spaced. Descending sweeps are supported. The point count is limited to 2 through 101 to keep execution and output size bounded.

The output directory must already exist. Omit `--output` to write CSV to standard output. Sensitivity mode always writes CSV and cannot be combined with `--format`.

## Supported parameters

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

The sweep endpoints and the base scenario are validated using the same rules as ordinary runs. Unsupported parameters, non-finite or out-of-range values, incomplete command options, and step counts outside the allowed range fail with a non-zero exit code.

## CSV fields

Each row represents one simulation:

- `scenario_name`: source scenario label.
- `parameter` and `parameter_value`: the swept input.
- `peak_ground_acceleration_g`: illustrative screening PGA proxy.
- `expected_damaged_buildings` and `expected_severe_or_collapsed_buildings`: expected values from the project's illustrative fragility assumptions.
- `expected_critical_facilities_severe_or_worse`: expected critical-facility count under the supplied fraction.
- `weighted_occupant_exposure_indicator_people_equivalent`: a weighted planning indicator, not a headcount or casualty estimate.
- `structural_damage_index_percent` and `resilience_score_0_to_100`: comparative indices defined by the model assumptions.

CSV text fields are quoted when they contain delimiters or quotes. Formula-like scenario names are prefixed before export to reduce spreadsheet formula-injection risk.

## Interpretation

This feature is a deterministic one-at-a-time sensitivity analysis. It is not Monte Carlo sampling, probabilistic uncertainty quantification, empirical model calibration, or an estimate of real earthquake outcomes. It inherits every limitation described in the [README](../README.md#model-and-interpretation): the attenuation expression and fragility thresholds are project-defined teaching assumptions, not validated seismic models or building-code curves. Do not use the output for structural safety decisions, casualty or loss estimates, evacuation planning, or emergency-response sizing.
