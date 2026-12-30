# Changelog

All notable changes to EASE are documented here.

## [Unreleased]

### Added

- Deterministic one-variable sensitivity sweeps with bounded validated inputs and CSV export.
- Dedicated sensitivity unit/CLI integration coverage and packaged sensitivity-analysis documentation.

## [1.0.0] - 2026-12-22

### Added

- C++17 earthquake scenario screening engine with explicit model assumptions.
- Scenario-file parsing, input validation, command-line overrides, and text/JSON output.
- Damage-state distribution, planning indicators, and comparative resilience score.
- C++ unit tests and optional Python CLI integration tests.
- Synthetic scenario, CI workflow, security policy, and complete project documentation.
- Explicit model assumptions and expected building counts by damage state in JSON output.
- ZIP/TGZ CPack packaging and CI-published Windows/Linux ZIP artifacts.
- Optional AddressSanitizer and UndefinedBehaviorSanitizer support.
- Additional regression tests for numeric parsing, bounded outputs, file size limits, and same-file protection.
- UTF-8 validation and byte-order-mark support for scenario names, with bounded streaming scenario-file reads.
- Ubuntu/Windows CI with extracted-package smoke tests, Ubuntu sanitizers, and weekly GitHub Actions update checks.
- Tag-triggered GitHub Release automation for Windows and Linux binaries.
- Updated actions/checkout and actions/upload-artifact to v7 after successful Ubuntu, Windows, and sanitizer CI on both dependency PRs.

### Notes

- This is the first functional implementation. The model is illustrative and is not validated for operational, engineering, casualty, or emergency-response use.
