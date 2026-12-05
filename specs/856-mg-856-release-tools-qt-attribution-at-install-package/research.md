# Research: MG-856 (R6-281)

## R1 Where the install-time page generator runs
- Decision: `install(CODE)` includes cmake/qt_attribution.cmake, which runs `mg_repo_check qt-attribution generate`
  (tool path from `$<TARGET_FILE:mg_repo_check>`).
- Rationale: the HTML parsing, JSON record and escaping rules need a real program for byte identity; CMake string
  handling cannot reproduce `json.dumps(sort_keys=True)` with `\uXXXX` escapes reliably. The CMake file is the
  install entry point the prompt names; the C++ program is the only tool it needs.
- Alternatives: pure CMake generator (rejected: fragile regex and escaping); keep Python (rejected: the goal).

## R2 Program start, ZIP and timeouts
- Decision: `cmake/check_package.cmake` extracts ZIPs (`cmake -E tar tf`, `file(ARCHIVE_EXTRACT)`) and runs launch
  checks (`execute_process` with `cmake -E env`, `TIMEOUT`); the C++ program never starts a process.
- Rationale: owner portable rule (programs, timeouts through CMake); mg_repo_check starts no process (repo_check.h).

## R3 Byte identity of JSON
- Decision: reuse `py::Value`/`py::dumps` (helpers/py_json.h, json.dumps exact with ensure_ascii) plus a recursive
  key sort for `sort_keys=True`.

## R4 Ordering of file walks
- Decision: emulate each Python ordering: `sorted(Path)` on Windows compares lower-cased path components
  (check_package, distribution package walk); `sorted(..., key=as_posix)` is a plain code-point sort (sbom, module
  pages use Path order).

## R5 Planted cases
- Decision: in the C++ self-tests with `--plant DIR` export, as in MG-844..851.

## R6 Hashes
- Decision: SHA-256 from the oracle source already linked into mg_repo_check; SHA-1 as a small header (FIPS 180-4).
