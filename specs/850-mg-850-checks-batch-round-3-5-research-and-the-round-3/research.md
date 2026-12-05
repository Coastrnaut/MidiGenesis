# Research: MG-850 (R6-274)

## R1 Where the registrations live
- Decision: the 15 names are registered in tests/governance/CMakeLists.txt (Round 3 research, guides),
  tests/round4_research.cmake and tests/round5_research.cmake; they all move to tests/repo_check/batches/r6-274.cmake.
- Rationale: one batch file per porting batch (MG-836 framework); tests/round3_research.cmake and
  tests/round3_guides.cmake named in the prompt register other checks (research review gate, guide facts check).
- Alternatives: editing the registrations in place (rejected: batch-parity reads registrations of mg_add_repo_check).

## R2 Guide check needs the registered CTest names
- Decision: `cmake -P` driver runs `ctest --show-only=json-v1 [-C cfg]` in the build tree, writes the JSON to a file
  and runs `mg_repo_check round3-guides --ctest-json FILE`.
- Rationale: the framework forbids process starts in C++; CMake execute_process is portable.
- Alternatives: static scan only (rejected: changes the cited-test source from `ctest` to `static`, a verdict change).

## R3 Python regex features without ECMAScript support
- Decision: lookbehinds `(?<![A-Za-z])` and `(?<![A-Za-z0-9+])` implemented as explicit character tests; Unicode
  `\w`/`lower()` in the anchor slug reproduced for Latin letters.
- Rationale: std::regex ECMAScript has no lookbehind; inputs are ASCII in those positions except headings.

## R4 Harness folding
- Decision: harness cases become `--self-test` planted cases inside each subcommand, plus `--plant DIR` to write the
  same cases to disk for the one-time parity run.
- Rationale: MG-847 precedent; one CTest per old harness name, no Python left.

## R5 Source register reader
- Decision: header-only C++ port in tools/repo_check/helpers/source_register.h; Python reader kept for out-of-batch
  importers (plan A1).
