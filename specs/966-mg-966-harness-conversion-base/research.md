# Research: Harness conversion base (MG-966)

## R1 Where the allow-list lives
- Decision: in the text of the `mg_r7_converted_test()` call; the check parses calls with a CMake regex over
  tests/**/*.cmake and tests/**/CMakeLists.txt (excluding tests/harness/planted/).
- Rationale: build-independent (runs in the Release suite with the other governance checks), reviewable in the diff.
- Alternatives: a generated manifest in the build tree (needs a configured tree; stale-file risk); a separate list file
  (drifts from the registration).

## R2 Include rule
- Decision: angle-bracket standard library and OS headers pass by a fixed rule; also the product-free support headers
  tests/support/mg_test_main.h and mg_temp_dir.h (verified product-free by the same check) and tests/harness/*.h.
  Everything else (quoted includes, include/, src/, third_party/, other tests/ folders, other tests/support headers)
  must be listed. Subject headers are refused even if listed.
- Rationale: the plan's planted case (a test including its subject header) and indirect inclusion through local helpers.

## R3 Link rule and the runner union
- Decision: the program's links are what `mg_r7_converted_test(... ALLOW_LINKS ...)` passes plus any
  `target_link_libraries(<program> ...)` call found elsewhere; any library not on the list, and any subject library,
  is a violation. Because programs are linked into a shared runner that links every product library, the check also
  refuses `mg::` qualified names and `namespace mg` blocks in a converted test source unless a header of that area is
  on the include list (a hand-written prototype cannot reach product code unnoticed).
- Alternatives: one runner per converted test (breaks the three-runner rule of MidiGenesisTestRunners.cmake).

## R4 Subprocess helper
- Decision: Win32 `CreateProcessW` with inherited pipes read on two threads, a job object for timeout kill, quoting by
  the MSVC argv rules; POSIX `posix_spawn` + `poll`. Start failure 0xC0000142/0xC000012D with no output is retried, at
  most 3 starts (as tests/journeys/r6/journeys.cmake and mg_unittest_parallel.py do).
- Alternatives: QProcess (Qt; not allowed in mg_core_tests programs), std::system (no capture, shell quoting).

## R5 JSON and sha256
- Decision: own test-only reader (objects, arrays, strings with escapes, numbers kept as their source spelling,
  true/false/null) and canonical writer (sorted keys, no whitespace); comparison returns the first differing JSON
  pointer. Test-only FIPS 180-4 sha256 checked against the NIST "abc" and empty-string vectors in the self-test.
- Rationale: T1 independence from core/json.h and the product sha256.
- Alternatives: nlohmann/json (not vendored), product Json (round trip).

## R6 Mutation driver in cmake -P
- Decision: `execute_process` per side with `RESULT_VARIABLE`, `OUTPUT_VARIABLE`, `ERROR_VARIABLE` and `TIMEOUT`; the
  verdict applies the side's own pass condition the way CTest does (exit 0, PASS regex if given replaces the exit
  check, FAIL regex fails, WILL_FAIL inverts). Tokens `@PYTHON@`, `@CORE_TESTS@`, `@QT_TESTS@`, `@SRC@`, `@BIN@`,
  `@WORK@` are substituted from -D arguments.
- Rationale: the same tool family as the other cmake -P checks; no Python in the new side.

## R7 Property snapshot
- Decision: `ctest --show-only=json-v1` on a configured tree, filtered with `string(JSON)` to the T2 properties;
  ENVIRONMENT kept as key list plus values with the build and source directory replaced by tokens; the command line
  itself is excluded (it changes by design). Snapshot written as canonical sorted text, one property per line.
- Alternatives: parsing CMake sources (misses foreach-generated names and directory-wide appended properties).

## R8 Holdout-name check without naming the holdout in committed files
- Decision: patterns built from pieces inside the check; plantings written at run time to the work folder; scanned
  files are only those named by registrations and tests/harness/; nothing under out/ is listed or opened.

## R9 Ordering with predecessors and C31
- Decision: no MG-966 task waits on MG-905/907 or M1; the pass record does. C31 interacts only through the snapshot
  baseline (taken from main after the converting group's last merge).
