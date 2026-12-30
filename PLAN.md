# EASE implementation plan

## Definition of done

- [x] Preserve the initial repository state before implementation (backup branch created; tag creation unavailable).
- [x] Establish a documented project scope and explicit model limitations.
- [x] Replace initialization stubs with a coherent C++17 scenario simulator.
- [x] Validate scenario-file and command-line inputs, including malformed, duplicate, unknown, non-finite, and out-of-range values.
- [x] Provide deterministic text and JSON output with a stable, documented schema.
- [x] Add unit and CLI integration tests for core calculations, validation, and error paths.
- [x] Provide a synthetic example, complete README, changelog, security guidance, and environment template.
- [x] Add continuous integration for Ubuntu and Windows plus an Ubuntu sanitizer job.
- [x] Upgrade GitHub Actions checkout and artifact upload dependencies to v7; both Dependabot PRs passed Ubuntu, Windows, and sanitizer checks before merge.
- [x] Add package extraction and executable smoke tests to CI.
- [x] Add tag-triggered release workflow and weekly GitHub Actions dependency updates.
- [x] Add main-branch CI concurrency so superseded runs are cancelled.
- [x] Run fresh CMake configure/build/test cycles with GCC 14.2 and Clang 17; both CTest targets passed on each compiler.
- [x] Confirm GitHub Actions passed on Ubuntu, Windows, and sanitizer jobs for the latest release-automation commit.
- [x] Build and upload ZIP packages for Ubuntu and Windows through GitHub Actions; package extraction and --version smoke tests passed.
- [x] Correct the severe/collapsed building label, add damage-state building counts and include model assumptions in JSON output.
- [x] Harden integer parsing, numeric whitespace checks, scenario line limits, and input/output same-file protection.
- [x] Review the final default-branch files and commit history; no secrets or trailing whitespace detected.
- [x] Verify clean GitHub-hosted checkouts using the README configure/build/test/package steps on Ubuntu and Windows; the runner checkout is fresh for every workflow execution.
- [ ] Run a manual local git clone from this execution environment (blocked: outbound DNS cannot resolve github.com).
- [x] Add automated GitHub Release publishing for version tags matching v*.
- [ ] Create and push v1.0.0 (blocked: no tag/ref creation or release-write operation is exposed by the connected GitHub tools).
- [x] Add deterministic one-variable sensitivity analysis with bounded input ranges, CSV export, spreadsheet-formula protection, and C++/CLI regression tests.

## Prioritized milestones

1. **Core simulation:** implement scenario data types, validation, transparent screening PGA proxy, illustrative damage-state distributions, and resilience score.
2. **CLI and configuration:** implement strict key/value scenario parsing, command-line overrides, text/JSON output, and file I/O error handling.
3. **Quality:** add C++ unit tests and Python standard-library CLI integration tests; verify clean builds.
4. **Delivery:** document assumptions and limitations, add CI, changelog, security policy, example scenario, and repository hygiene.
5. **Release verification:** confirm the main branch and CI results; retain explicit blockers for fresh-clone verification and tag creation.
6. **Scenario analysis:** add one-at-a-time parameter sweeps that export comparable output rows without changing the single-scenario simulation path.

## Scope decisions

The repository identifies the product as a C++ earthquake impact and resilience simulation engine. C++17 and CMake are therefore retained as the primary implementation. Python is used only as an optional CLI integration-test harness. The initial repository has no validated scientific model or real inventory data, so the first implementation is an explicitly illustrative screening simulator. It does not claim operational or engineering validity and does not generate casualty or loss predictions.
