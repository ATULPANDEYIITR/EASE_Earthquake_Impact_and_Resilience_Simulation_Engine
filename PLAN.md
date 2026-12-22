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
- [x] Run fresh CMake configure/build/test cycles with GCC 14.2 and Clang 17; both CTest targets passed on each compiler.
- [x] Confirm GitHub Actions passed on Ubuntu, Windows, and sanitizer jobs for the implementation and packaging commits.
- [x] Build and upload ZIP packages for Ubuntu and Windows through GitHub Actions.
- [x] Correct the severe/collapsed building label, add damage-state building counts and include model assumptions in JSON output.
- [x] Harden integer parsing, numeric whitespace checks, scenario line limits, and input/output same-file protection.
- [x] Review the final default-branch files and commit history; no secrets or trailing whitespace detected.
- [ ] Run the README procedure from a fresh Git clone (blocked: outbound DNS in the execution environment cannot resolve github.com).
- [ ] Create a Git release tag (blocked: no tag or release creation operation is exposed by the connected GitHub tools).

## Prioritized milestones

1. **Core simulation:** implement scenario data types, validation, transparent screening PGA proxy, illustrative damage-state distributions, and resilience score.
2. **CLI and configuration:** implement strict key/value scenario parsing, command-line overrides, text/JSON output, and file I/O error handling.
3. **Quality:** add C++ unit tests and Python standard-library CLI integration tests; verify clean builds.
4. **Delivery:** document assumptions and limitations, add CI, changelog, security policy, example scenario, and repository hygiene.
5. **Release verification:** confirm the main branch and CI results; retain explicit blockers for fresh-clone verification and tag creation.

## Scope decisions

The repository identifies the product as a C++ earthquake impact and resilience simulation engine. C++17 and CMake are therefore retained as the primary implementation. Python is used only as an optional CLI integration-test harness. The initial repository has no validated scientific model or real inventory data, so the first implementation is an explicitly illustrative screening simulator. It does not claim operational or engineering validity and does not generate casualty or loss predictions.
