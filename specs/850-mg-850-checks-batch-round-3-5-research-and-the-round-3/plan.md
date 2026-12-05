# Implementation Plan: Checks batch: round 3-5 research and the round 3 guides

**Branch**: `feat/mg-850-checks-round3-5-research` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/850-mg-850-checks-batch-round-3-5-research-and-the-round-3/spec.md`

## Summary

Port four Python checks (Round 3 research notes, Round 4 research note, Round 5 song craft register, Round 3/4 guides)
and the source register reader they import into `mg_repo_check` subcommands (`round3-research`, `round4-research`,
`round5-research`, `round3-guides`) plus a header-only reader in the helper layer (`helpers/source_register.h`). The
three Python harnesses (Round 3 research, Round 4 research, Round 3 guides) become the subcommands' `--self-test`
planted cases; the Round 5 self-test moves with its check. The guide tests get their CTest name list from a
`cmake -P` driver (`tests/repo_check/r6-274/guides_driver.cmake`) that runs `ctest --show-only=json-v1` and passes the
JSON file to the subcommand (`--ctest-json`), so the program starts no process. Registrations move under unchanged
names into `tests/repo_check/batches/r6-274.cmake`; the parity record is `tests/repo_check/parity/r6-274.json` with the
full lines in `.autonomy/evidence/MG-850/parity.md`.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake >= 3.25 script mode for the driver
**Primary Dependencies**: mg_repo_check framework (MG-836); header helpers `helpers/py_json.h` (order-keeping JSON,
Python strip/split, universal-newline reading, json.dumps), `checks/a11y_text.h` (cells, regex conveniences); mg_core
only through the existing link (JSON reader not needed here)
**Storage**: files only (Markdown notes and guides, register JSON files, SQL migrations, ctest JSON list)
**Testing**: CTest (`mg_add_repo_check`, a driver test per guide), planted self-test cases, parity runner (Python, run
once for evidence under the slot's out/ folder, never registered)
**Target Platform**: Windows x64 now; the code is portable (no Win32, cmd, powershell)
**Project Type**: repository tooling (tools/repo_check)
**Performance Goals**: each check under 10 s; the self-tests under 60 s (Python harnesses took up to 300 s)
**Constraints**: Qt-free, offline, no process start in C++, no download, identical verdicts and lines
**Scale/Scope**: 4 checks, 1 reader, 15 CTest names, about 120 planted cases

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; no WSL/MinGW. PASS.
- II Offline, deterministic core: no network, no provider, mg_core untouched (no src/ change). PASS.
- III Modular: one source file per check, self-registering; no shared list edited besides the batch file. PASS.
- V Test-first: planted cases are written from the harness list before the check body; parity before deletion. PASS.
- VI Honest claims: verdicts compared by digest on every case; deviations listed. PASS.
- VII Privacy: hygiene rules (profile path, key string) kept; evidence logs carry no home path. PASS.
- Owner rule C++ first (2026-12-04): Python harnesses removed; the reader stays only for out-of-batch importers
  (Assumptions). PASS with documented exception.

## Project Structure

### Documentation (this feature)

```text
specs/850-mg-850-checks-batch-round-3-5-research-and-the-round-3/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/helpers/source_register.h     load_register port (research dir | register dir | legacy file)
tools/repo_check/checks/r6_274_text.h/.cpp     shared text helpers of the batch (sections, tables, regex findall,
                                                Unicode-aware lower for Latin letters, planted-root writer)
tools/repo_check/checks/round3_research.cpp    round3-research (+ --self-test, --plant DIR)
tools/repo_check/checks/round4_research.cpp    round4-research (+ --self-test, --plant DIR)
tools/repo_check/checks/round5_research.cpp    round5-research (+ --self-test, --plant DIR)
tools/repo_check/checks/round3_guides.cpp      round3-guides (+ --self-test, --plant DIR)
tests/repo_check/batches/r6-274.cmake          the 15 registrations
tests/repo_check/r6-274/guides_driver.cmake    ctest --show-only=json-v1 -> mg_repo_check round3-guides
tests/repo_check/parity/r6-274.json            parity record
removed: scripts/round3_research_check.py, scripts/round4_research_check.py, scripts/round5_research_check.py,
         scripts/round3_guides_check.py, tests/scripts/test_round3_research_check.py,
         tests/scripts/test_round4_research_check.py, tests/scripts/test_round3_guides_check.py,
         tests/round4_research.cmake, tests/round5_research.cmake (registrations moved; includes dropped from
         tests/governance/CMakeLists.txt together with the moved add_test blocks)
kept:    scripts/source_register.py (imported by out-of-batch checks; see Assumptions)
```

**Structure Decision**: one check file per old script, as MG-844..847 did; batch-specific helpers in a batch header so
no shared helper list changes (the program globs checks/*.cpp).

## Design

- **Reader** (`source_register.h`): returns a `py::Value` dict in the legacy shape `{header keys..., sources, feature_map,
  excluded}`; sources sorted by the first number in the relative path (then the path), feature_map likewise, both from
  a recursive `*.json` walk; precedence exactly as `load_register` (dir with register/ -> register; dir with
  header.json -> files; dir -> dir/sources.json; missing sources.json beside register/ -> register; else read the
  file). Errors become exit 2 with `ERROR ...` messages of the same shape (the message text after the colon is the
  C++ error text; only the exit code and prefix are compared for unreadable input).
- **round3-research**: `--feature MG-304..MG-308|all` (default all), `--root`. Common rules and the five profiles
  ported line by line; contrast ratio in double with `{:.2f}` formatting equal to Python's `f"{x:.2f}"`.
- **round4-research**: `--feature MG-583` (required, choices), `--root`, `--register`.
- **round5-research**: `--root`, `--note`, `--register`, `--self-test` (the 20 mutations in memory against the real
  root, as the Python self-test did).
- **round3-guides**: `--feature`, `--root`, `--tests-file FILE`, `--ctest-json FILE` (replaces `--ctest/--build-dir/
  --config`; the driver produces the file), static scan fallback through the framework file list (`--files`).
  Lookbehinds of the Python regexes are implemented by hand (preceding-character test), the GitHub slug with a
  Unicode-aware word test for Latin letters.
- **Self-tests**: each harness case becomes one planted case: in-memory mutation of the note text or register value
  evaluated against the real root (research checks), or a temp tree built like the harness (guides: inputs, guide,
  link targets). Missing-note cases use an empty temp tree. Summary lines kept:
  `round4 research negative: N/N mutations rejected, 0 failures`, `round5 research negative: ...`,
  `round3 guides selftest: all N defects detected`, and for Round 3 `round3 research selftest: all N defects detected`
  (the old unittest test had no pass expression).
- **Plant mode** (`--plant DIR`, parity only): writes every planted case as a self-contained root (legacy
  `sources.json` written with `json.dumps(indent=2, ensure_ascii=False)` bytes) so the parity runner can run the
  Python script and the subcommand on the same files.
- **Registrations**: `mg_add_repo_check` with the old pass expressions; the four guide tests are plain `add_test`
  driver tests appended to `MG_REPO_CHECK_REGISTRATIONS` (as `ux.screenshot_inventory_plan` in r6-271), TIMEOUT kept.
  The test properties `PROCESSORS 4` of `research.round3_negative` in tests/CMakeLists.txt keep working (the name
  stays); dropping it is left to the shared-list owner (no need to edit a shared line).

## Assumptions

- A1 (lead decision, reversible): scripts/source_register.py stays while out-of-batch Python checks import it; its
  C++ port lands here and its parity (canonical JSON equality on the committed register and on a legacy file) is in
  parity.md; it is not listed under `replaces` in the parity record.
- A2: the round3_guides `--ctest/--build-dir/--config` options are replaced by `--ctest-json` (the driver runs ctest);
  no test or guide passes the old options except the moved registrations.
- A3: unreadable-input messages keep their prefix and exit code; the trailing OS error text may differ (Python
  exception text vs C++ text). Parity compares exit codes and defect lines; unreadable-input lines are compared on the
  prefix up to the colon.
- A4: Python `str.lower()` and `\w` on non-ASCII text are reproduced for Latin-1 and Latin Extended-A letters; other
  scripts are treated as non-letters. The current inputs contain no other letters in the affected positions (verified by
  parity on the current tree).
- A5: the round3 self-test runs mutations in memory against the real tree instead of copying files into temp roots;
  the plant mode reproduces the harness's temp roots for parity.

## Known issues

- LOW (analyze E1/E2, applied to tasks): process-start grep and the driver failure message are explicit in T022/T013.
- LOW: the 10 s / 60 s performance goals are plan targets only, not spec criteria.

## Complexity Tracking

| Exception | Why needed | Simpler alternative rejected because |
|---|---|---|
| scripts/source_register.py kept | nine out-of-batch importers | private copies in nine scripts would duplicate the reader |
