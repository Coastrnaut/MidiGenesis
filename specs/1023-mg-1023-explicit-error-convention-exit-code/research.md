# Research: MG-1023 explicit error convention, exit-code table, no-throw helpers

Facts are from round8/integ c4b46f8aa and the F08 planning note (round8/plan-f07-f08, §2.1, §2.3, §3.2, §9).

## R1. Where the new headers live

- **Decision**: header-only files in `include/midigenesis/core/` (`errors.h`, `exit_codes.h`, `text.h`).
- **Rationale**: `mg_platform` exports `include/` publicly (src/CMakeLists.txt:40-42) and `mg_ledger_lib` links
  `mg_platform` alone (tools/ledger/CMakeLists.txt:38), so header-only code there is usable by mg_core, every tool and
  mg_ledger without a new target. No edit of src/CMakeLists.txt (shared file S6, not ours) is needed.
- **Alternatives**: a new `mg_util` library (planning note Q1 alternative): a new target for a few inline functions;
  rejected. `.cpp` files in mg_platform: needs an S6 edit; rejected for now (a later F09 split may move bodies).

## R2. Canonical exit table placement

- **Decision**: the canonical numbers and meaning keys move to `core/exit_codes.h` as `constexpr` data; the studio
  `ExitCode` enumerators are initialised from those constants (same values), and `exitTable()` in studio_core.cpp keeps
  its wording rows; the unit test checks that every studio row's number and key equal the canonical row.
- **Rationale**: `mgl/exit_codes.h` (mg_core) and `tools/evidence/cli.h` cannot include `src/cli/studio_core.h`
  (CLI library, not core). A core header lets every table be checked at compile time.
- **Alternatives**: keep the table in studio_core.h and only add a test that links mg_studio_cli: covers the studio
  tables but not the evidence and MGL constants at compile time; rejected as weaker.

## R3. Exit code 6: "export" vs MGL "Generation"

- **Decision**: treat MGL `CliExit::Generation` as an alias of key `export` (legacy table already reads "generation or
  export failure"); the agreement table records the alias explicitly.
- **Rationale**: same number, same class of failure, no output change.

## R4. repo_check exit meaning

- **Decision**: keep 0 ok, 1 defects, 2 error (planning note Q4 default); name it once in `core/exit_codes.h` as
  `kRepoCheckTable` with the reason, and `static_assert` the repo_check.h constants against it.
- **Rationale**: every `mg_add_repo_check` CTest registration relies on 1 = defects.

## R5. Boundary mappings

- **Decision**: header-only, opt-in: `tools/evidence/error_map.h` `fromHelperError(const mg::Error&)` returns an
  `EvidenceError` (does not throw): `io.<d>` -> exit 3, code `evidence.io.<d>`; `json.*` -> exit 5,
  `evidence.validation.json`; `proc.*` -> exit 1, `evidence.internal.proc`; anything else -> exit 1,
  `evidence.internal.unmapped`. The message is `<helper code>: <helper message>`. In `repo_check.h`,
  `exitForHelperError(const mg::Error&)` returns `kExitError` (2) for every error.
- **Rationale**: matches existing envelope codes (`evidence.io.read`, `evidence.io.write`, `evidence.validation.json`
  are already used by 59 throw sites); no existing call site changes, so RC1 behaviour is untouched. The header is not
  included by any existing translation unit, so the mg_evidence binary does not change.
- **Alternatives**: migrate existing throw sites now: changes RC1 binaries in the paid window; rejected (later F08
  features move callers when they touch them, after the window).

## R6. String helper semantics

- **Decision**: ASCII-only: `asciiLower` maps `A`-`Z` only (equals `std::tolower` in the "C" locale, which the product
  never changes); `trim` removes ` \t\n\r\f\v` both sides; `split(s, ch)` keeps empty fields and gives `[""]` for an
  empty string; `join` with a separator string; `replaceAll(s, from, to)` returns `s` for empty `from`; `crlfToLf`
  replaces only `\r\n`.
- **Rationale**: these match the common local copies (planning note §2.3 "Strings"); Python `splitlines` stays a
  separate helper in repo_check (not moved).

## R7. Which callers move now

- **Decision**: seven file-local copies outside RC1 paths: `lower` in src/mgl/parser.cpp:36, src/mgl/fixits.cpp:18,
  src/mgl/editor.cpp:106, src/mcp/tool_registry.cpp:21, src/mcp/host_config.cpp:22, src/mcp/inspection_tools.cpp:85;
  `replaceAll` in src/mgl/diagnostic_census.cpp:33. Each is read at implement time; a copy that is not byte-identical
  (for example a different whitespace set or locale use) is left and noted. The final list is confirmed against the
  MG-1006 caller map.
- **Rationale**: bounded, covered by existing MGL/MCP tests; proves the header in real callers without touching
  tools/evidence, tools/ledger or tests.

## R8. Test placement

- **Decision**: `tests/core/util/errors_text_check.cpp` in the `mg_core_tests` runner with four CTest names
  (`core.util_errors`, `core.util_text`, `core.util_exit_table_agree`, `core.util_error_boundaries`). The agreement
  test links `mg_studio_cli` (as `r6_studio_core_check` does, tests/core/CMakeLists.txt:686) to read the studio
  run-time tables. The boundary test only adds the include folders `tools/evidence` and `tools/repo_check` (headers
  only) and is registered inside `if(TARGET mg_evidence_lib)`.
- **Rationale**: one program, existing runner, no new runner.
