# Research: MG-843 (R6-267)

## R1 How the oracle runs product programs portably
- Decision: a `cmake -P` driver runs `mg_core_tests metric_tool ...` with `execute_process` (OUTPUT_FILE, TIMEOUT,
  RESULT_VARIABLE); the C++ oracle only reads files.
- Rationale: owner portable rule (running programs, timeouts and logs go through CMake/CTest); `popen`/`_popen` are not
  standard C++ and CreateProcess is Win32.
- Alternatives: `std::system` with shell redirection (needs `cmd` on Windows, rejected); `_popen` (non-standard).

## R2 JSON in the oracle
- Decision: own minimal parser inside the oracle sources.
- Rationale: the product JSON (`mg::Json`) lives in mg_core; reusing it would break independence (Clarification Q1).
- Alternatives: third-party header (download, rejected); product JSON (rejected).

## R3 Independence evidence
- Decision: build-generated target list (`file(GENERATE)` with `$<TARGET_PROPERTY:...,INCLUDE_DIRECTORIES>` and a
  configure-time link closure) checked by a CMake script; planted EXCLUDE_FROM_ALL targets prove detection end to end.
- Rationale: the list comes from the real target properties, so a link added anywhere (target_link_libraries in any
  file) is seen; planted targets use the same registration path as real oracles.
- Alternatives: grep of CMakeLists text (misses indirect links), fixture text files only (does not exercise the
  generator path).

## R4 Planted defects for value parity
- Decision: `check --perturb case:metric:delta` and `--flip-unknown case:metric` alter the product value in memory;
  the Python side receives the same plant through a scratch wrapper tool (parity evidence only, not committed).
- Rationale: identical plant on both sides gives comparable verdicts; no product change needed.

## R5 Python numeric semantics
- Decision: non-negative modulo helper, `std::nearbyint` for Python `round` (half-even), `std::floor(x+0.5)` where the
  Python uses it, IEEE doubles throughout.
- Rationale: identical values within 1e-9 (summation order differences are ~1e-15).
