# Research: MG-969

## R1 Runner and subprocess model
- Decision: every converted check is a product-free program on `mg_core_tests` that starts the CLI with the MG-966
  subprocess helper (argv, environment, working directory, timeout, captured stdout/stderr and exit code). The Qt
  programs keep their DLL search through the test's ENVIRONMENT (PATH, QT_PLUGIN_PATH), which the child inherits.
- Rationale: the old checks are already black-box process checks; the runner is in every preset.
- Alternatives: `mg_qt_tests` for the workspace checks (would link Qt into a test that needs none).

## R2 Timeouts per child
- Decision: keep each old per-call timeout as a hand-written constant (adherence 240 s, album/analyze/option/compose 300 s,
  version JSON as in the old file); the CTest TIMEOUT stays the outer bound.

## R3 JSON and hashes
- Decision: JSON outputs (adherence document, analyze report, export report, version JSON, compose report, album
  manifest) are read with the test-only reader of MG-966; equality of reports compares parsed values with the old
  rules (golden equality names missing and extra items; "same keys in the same order" uses the reader's key order).
  SHA-256 of files (unchanged-file checks, manifest hashes, workspace byte-identity) uses the test-only sha256.
- Rationale: T1 (no round trip through product JSON or hash code).

## R4 Metre reader
- Decision: a test-only SMF reader in tests/scripts/midi_info.cpp: header `MThd` (format, tracks, division), per track
  `MTrk` length, VLQ delta times, running status, meta events 0x03/0x51/0x58/0x06, SysEx 0xF0/0xF7, channel events with
  1 or 2 data bytes; note-on with velocity > 0 counted. Output lines identical to the old ones (tempo list rounding as
  Python `round(x, 2)` printed with Python list syntax, length `end/div` with `{:.0f}` rounding half to even).
- Rationale: the pass regex reads only `timesig=`; the information line is kept for people reading the log. Python's
  `round` and `.0f` both round half to even; the C++ code uses `std::nearbyint` under the default rounding mode and
  formats lists as `[a, b]` with Python float repr (shortest round trip, `.0` kept for integral values).
- Alternatives: dropping the information line (changes the output a person compares; kept for equivalence).

## R5 Removal proof for mg_unittest_parallel.py
- Decision: evidence/mg_unittest_parallel.removal-proof.txt holds (a) `git grep -n mg_unittest_parallel` over tests/,
  cmake/, tools/, scripts/, CMakeLists.txt and CMakePresets.json with only comment hits listed and reworded, and (b) a
  search of `ctest --show-only=json-v1` of the configured Release build for the name with zero hits. The research tools
  under docs/lab/eng-support/tools/ that mention it are reported to research (research-owned).

## R6 Honesty reasons
- Decision: the `python-checks` entry loses each converted program key in that file's commit; the converted programs
  fall under the `test-runners` entry (key `mg_core_tests.exe`), whose reason matches the converted closing OK lines.
  The metre checks print `timesig=` rather than a closing OK line, so the `midi-info` entry becomes a `match` entry on
  `cli\.generate_profile_metre_.*_check` (match is tried before programs) with the reason reworded for the C++ reader.

## R7 Version JSON check without Python
- Decision: same steps: run each program's `--version --json` and plain `--version`, the extra-argument refusal, the
  configure-time capture in script mode (`cmake -P cmake/MidiGenesisBuildProvenance.cmake` with the same -D values)
  outside git, in a clean temporary repository and after an uncommitted change (git from `MG_GIT` or the search path,
  same environment isolation variables), and an exported bundle's manifest `build` object. The user-name rule reads
  USERNAME/USER from the environment as the old check does.

## R8 Planted output defects for the mutation runs
- Decision: a test-only forwarding executable `mg_cli_mutant` (tests/scripts/standins/cli_mutant.cpp, its own
  `add_executable` linking only mg_test_harness, never registered as a test) is passed in place of the CLI path to both
  the old and the new check. It runs the real program named by `MG_MUTANT_REAL` with the same arguments and applies the
  mutation named by `MG_MUTANT` (`exit=<n>`, `drop-line=<regex>`, `replace=<from>=><to>` on stdout or stderr,
  `json-drop=<key>` on a written JSON file, `truncate=<file glob>`), so old and new see the same defect.
- Rationale: the checks take one executable path; a forwarding stand-in plants defects without editing tracked files.
- Alternatives: committed defective outputs (the checks run the program themselves, so they would not be read).
