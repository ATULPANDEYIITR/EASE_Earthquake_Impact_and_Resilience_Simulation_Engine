# EASE engineering progress

## Baseline

- Default branch: main.
- Starting commit: bd54250acc4d0c0ace08938a2735aa4efec32159 (Initialize project structure).
- Starting repository contained only .gitignore, CMakeLists.txt, README.md, main.cpp, and main.py; README and both entry points were initialization stubs.
- No GitHub issues or pull requests existed at the initial review.
- GitHub repository metadata confirmed admin and push permissions.
- Preserved the exact baseline commit on branch backup-before-agent -> bd54250acc4d0c0ace08938a2735aa4efec32159.

## Decisions

- Keep C++17/CMake as the product implementation.
- Python is used only for standard-library CLI and package smoke tests.
- Keep the earthquake model explicitly illustrative; do not imply operational hazard, casualty, loss, safety, or habitability prediction.
- Treat EASE as a local CLI product. No server, hosting provider, or web deployment target exists.
- Release automation is triggered by a pushed version tag. The available GitHub connection cannot create tags or releases directly.

## Completed

- [x] C++17 simulator, strict scenario parser, CLI, text/JSON output, synthetic example and documentation.
- [x] Corrected severe/collapsed building output terminology.
- [x] Added expected building counts by damage state and model parameter metadata to JSON.
- [x] Added numeric validation, same-file protection, UTF-8 validation, UTF-8 BOM support, 4096-byte line cap, and 65536-byte total scenario-file cap.
- [x] Added regression tests for malformed numbers, file-size boundaries, UTF-8, BOM, output bounds, and JSON output.
- [x] Added ZIP/TGZ packaging and CI package extraction/--version smoke tests.
- [x] Added Ubuntu and Windows CI matrix plus Ubuntu ASan/UBSan test job.
- [x] Added main-branch CI concurrency cancellation for superseded runs.
- [x] Added weekly Dependabot updates for GitHub Actions.
- [x] Added tag-triggered GitHub Release workflow using the built-in GITHUB_TOKEN; no manual release token is stored.
- [x] GitHub Actions passed Ubuntu, Windows, and sanitizer jobs for the latest release-automation commit 6b778a4826ff946bb04b4593950039b979dec825.
- [x] Package smoke tests passed on Ubuntu and Windows for the latest commit. macOS automated testing was removed from the matrix because GitHub did not assign a macOS runner during repeated runs; macOS remains unverified.
- [x] Merged Dependabot PR #1: actions/upload-artifact v4 -> v7 (PR CI run 51090404380 passed Ubuntu, Windows, and sanitizer jobs).
- [x] Merged Dependabot PR #2: actions/checkout v4 -> v7 (refreshed PR CI run 51091025762 passed Ubuntu, Windows, and sanitizer jobs).
- [x] Secret-pattern and trailing-whitespace review completed without findings.
- [x] Backup branch remains unchanged: backup-before-agent -> bd54250acc4d0c0ace08938a2735aa4efec32159.

## Remaining / blocked

- [ ] macOS build and package verification remain unverified; the default CI/release matrix uses the two platforms verified here.
- [ ] Create and push v1.0.0, then verify the automated GitHub Release. The connected GitHub tools expose no tag/ref creation or release-write operation.
- [ ] Manual local git clone is blocked because outbound DNS in this execution environment cannot resolve github.com. Fresh GitHub Actions checkouts have been built, tested, packaged, extracted, and smoke-tested on Ubuntu and Windows.
- [ ] No web deployment: EASE is a local C++ CLI.

## Latest verified repository state

- Latest main commit before this progress update: 65ffcf28309bea0eef33ee872fe7684ff8fa2eb6 (both dependency PRs merged).
- Post-merge CI run 51091255588 passed: Ubuntu, Windows, and AddressSanitizer/UndefinedBehaviorSanitizer; both ZIP packages were uploaded and smoke-tested.
- Current release workflow: .github/workflows/release.yml (enabled).
- Current CI workflow: .github/workflows/ci.yml.
- Current automation: .github/dependabot.yml.
- Latest verified CI run: https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/actions/runs/51091255588
- Latest CI workflow: https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/actions/workflows/ci.yml
- Latest release workflow is configured but has not been triggered because no version tag exists.
- No paid services, new stored secrets, runtime services, or environment variables are required.


## 2026-12-30 development: bounded sensitivity analysis

### Completed

- [x] Added a reusable C++17 one-variable sensitivity-analysis API for nine numeric scenario parameters.
- [x] Added inclusive linear sweeps with descending-range support, endpoint validation, and a 2–101 point execution cap.
- [x] Added CSV output with quoted text fields and spreadsheet-formula neutralization for scenario labels.
- [x] Added CLI options `--sensitivity`, `--from`, `--to`, and `--steps`; preserved the existing single-scenario text/JSON path.
- [x] Added dedicated C++ sensitivity tests and Python CLI regression tests for ordering, bounds, CSV output, invalid inputs, and output-file writing.
- [x] Documented supported parameters and interpretation limits in README.md and docs/SENSITIVITY_ANALYSIS.md.
- [x] Added the sensitivity guide to CPack archives and extended package smoke tests to require it.
- [x] Updated CHANGELOG.md and PLAN.md.

### Verified CI

- Initial feature validation passed on Ubuntu, Windows, and AddressSanitizer/UndefinedBehaviorSanitizer: [run 52674989216](https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/actions/runs/52674989216).
- Final code and packaging validation passed on Ubuntu, Windows, and AddressSanitizer/UndefinedBehaviorSanitizer: [run 52675132660](https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/actions/runs/52675132660).
- Both final platform builds passed all three CTest targets; both ZIP packages passed extraction and executable smoke checks.

### Review state

- Development branch: `feature/sensitivity-analysis-2026-12-30`.
- Pull request: [#4 - Add bounded sensitivity analysis and CSV export](https://github.com/ATULPANDEYIITR/EASE_Earthquake_Impact_and_Resilience_Simulation_Engine/pull/4).
- Last verified code commit: `cbb991ef2cf1b6e2d69b5ca5aada88b5d7a3ff62`.
- The default branch remains unchanged. The pull request is intentionally left open as a draft for review.
- The new sensitivity capability inherits the illustrative model's limitations; it is not a validated seismic hazard, structural safety, loss, casualty, or emergency-response model.
