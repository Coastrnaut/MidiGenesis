# Implementation Plan: Checks batch: UX inventory and capability

**Branch**: `feat/mg-844-checks-ux-inventory` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/844-mg-844-checks-batch-ux-inventory-and-capability/spec.md`

## Summary

Port `scripts/ux_inventory.py`, `scripts/ux_gui_inventory.py` (library), `scripts/ux_capability_check.py` and
`scripts/ia_catalogue_check.py` to `mg_repo_check` subcommands (`ux-inventory`, `ux-gui-inventory`, `ux-capability`,
`ia-catalogue`), switch their CTest registrations to the subcommands under the same names and pass expressions, fold
the three Python harnesses (`tests/scripts/test_ux_inventory.py`, `test_ux_capability_check.py`,
`test_ia_catalogue_check.py`) into planted self-test cases, prove parity old vs new on the current tree and on every
planted fixture, then delete the seven Python files in the switch commit.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25 script mode, CTest

**Primary Dependencies**: the MG-836 `mg_repo_check` framework (registry, helpers, `mg_add_repo_check`); no new library

**Storage**: files only (UX documents, inventory JSON/Markdown, catalogue JSON)

**Testing**: CTest; planted self-tests inside the subcommands (`--self-test`); a `cmake -P` driver for the live drift test

**Target Platform**: Windows x64 now; code must stay portable (no Windows-only API)

**Project Type**: repository tooling (one CLI program)

**Performance Goals**: each check under 10 s on the current tree; drift test within its 120 s timeout

**Constraints**: Qt-free, offline, no process start from C++, no `cmd`/`powershell`, byte-identical generator output

**Scale/Scope**: about 1,240 lines of Python checks and 540 lines of harnesses to port

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change) |
| III Modular, safe integrations | Pass: tooling only |
| V Test-first, evidence-backed | Pass: planted self-tests written with the port; parity record before deletion |
| VI Honest quality | Pass: parity is measured on real runs of both tools |
| VII Provenance, privacy | Pass: no credentials; the drift driver removes the developer API key variable before starting the studio tool |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/844-mg-844-checks-batch-ux-inventory-and-capability/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── ux_json.h / ux_json.cpp        # order-preserving JSON value, Python-compatible parser errors and json.dumps writer,
│                                   # Python repr/str helpers, universal-newline reading (no subcommand)
├── ux_gui_inventory.h / .cpp       # static named-object scan of src/gui (subcommand ux-gui-inventory; library for two checks)
├── ux_capability.cpp               # subcommand ux-capability (+ planted cases of the old harness)
├── ia_catalogue.cpp                # subcommand ia-catalogue (+ planted cases)
└── ux_inventory.cpp                # subcommand ux-inventory: build, render, check, generate, screenshots (+ planted cases)
tests/repo_check/
├── batches/r6-268.cmake            # the six registrations of this batch
├── parity/r6-268.json              # parity record
└── r6-268/ux_inventory_driver.cmake  # cmake -P: runs the studio tool 3x offscreen, then mg_repo_check ux-inventory
tests/qt/CMakeLists.txt, tests/round3_ux.cmake, tests/governance/CMakeLists.txt   # old registrations removed
scripts/generated_files.py, tests/r6/process/test_generated_files.py, scripts/ux_wireframes.py  # private copies of
                                                                       # the two functions they imported
```

## Design

1. **Subcommands** (contract: [contracts/cli.md](contracts/cli.md)). Each mirrors its script's options and output:
   - `ux-gui-inventory [--json]`: the scan (literal `setObjectName`, the 19 naming helpers, known dynamic sites and
     families); text table or `json.dumps(indent=1)` output; exit 1 on extractor errors.
   - `ux-capability [--map FILE] [--ia FILE]`: map parsing, field, stale, orphan, reach and IA rules, inventory
     cross-check; same `ERROR ...` lines and summary; exit 2 when map or IA cannot be read.
   - `ia-catalogue [--gui-inventory FILE] [--write-md]`: coverage, item rules, reachable rule, owner rule, Markdown
     rendering and staleness; same `ORPHAN`/`DEFECT` lines and summary.
   - `ux-inventory check|generate --live FILE...` and `ux-inventory screenshots --stage DIR...`: merge three live runs
     (dialog union as before), build the inventory (ids, gaps, counts, source-scanned dialogs), path-leak guard,
     oracle, drift diff, Qt-minor fallback, review references, render. `ux-inventory build --live FILE --out-json F
     --out-md F` writes the build of one live file (used by parity and planted cases).
2. **No process start in C++**: `tests/repo_check/r6-268/ux_inventory_driver.cmake` (MODE=check|generate|screenshots)
   sets `QT_QPA_PLATFORM`, unsets `MIDIGENESIS_DEV_ANTHROPIC_API_KEY`, runs `<mg_studio_tests> ux_inventory --json
   liveN.json` three times with `execute_process` (TIMEOUT 300 each), keeps the live files in the build tree and runs
   `mg_repo_check ux-inventory <mode> --root <src> --live ...`. Screenshots: tool runs per platform with
   `--screenshots DIR --no-triggers`, then `ux-inventory screenshots --stage DIR...` verifies hashes and copies.
3. **Python-compatible text model**: files are read with universal newlines (CRLF/CR to LF, as Python `read_text`);
   JSON keeps key order (Python dict) and is written exactly like `json.dumps(indent=N, ensure_ascii=False)`;
   comparisons of JSON values use Python equality (dict order-insensitive, `True == 1`); `sorted()` of Paths on
   Windows is case-insensitive, so directory listings sort by lower-cased name; regular expressions of the scripts are
   implemented as explicit scanners with the same matching semantics (no lookbehind in std::regex; no recursion
   limits on large files); JSON parse errors reproduce Python's `json` messages (`Expecting value: line L column C
   (char N)` and siblings) because planted cases print them.
4. **Planted self-tests** fold in every harness case: 20 capability cases (baseline plus 19 planted) (from a temporary copy of `src/gui` and the
   two UX documents), 31 IA catalogue cases (28 mutations, stale Markdown, 3 input defects, plus the valid catalogue)
   with the extra line `ia catalogue selftest: all N defects detected`, and the 13 UX inventory unit cases on
   synthetic live enumerations plus drift-check plants. A hidden option `--plant DIR` writes every planted case of a
   subcommand to `DIR/<case>/` so the parity driver runs old and new on exactly the same fixtures.
5. **Registrations** (`tests/repo_check/batches/r6-268.cmake`): `ux.capability_map`, `ux.capability_map_negative`,
   `governance.ia_catalogue`, `governance.ia_catalogue_negative` through `mg_add_repo_check` with the old pass
   expressions; `ux.inventory_negative` (`ux-inventory --self-test`) and `ux.inventory_drift` (custom `add_test` of the
   driver, RUN_SERIAL, TIMEOUT 120, the old ENVIRONMENT) only when `TARGET mg_studio_tests` exists, as before; the
   drift registration is appended to the `MG_REPO_CHECK_REGISTRATIONS` property so batch parity sees it.
6. **Callers outside the batch**: `scripts/generated_files.py` and `tests/r6/process/test_generated_files.py` import
   `ux_inventory.render_md`; `scripts/ux_wireframes.py` imports `ux_capability_check.parse_map`. They get private
   verbatim copies (MG-840 and MG-845 port those files later); their CTests keep passing.
7. **Parity**: `.autonomy/evidence/MG-844/parity_run.py` (evidence only, `python -I`, run before deletion with the old
   scripts present) runs old and new on the current tree and on every `--plant` fixture; for the UX inventory it feeds
   the same recorded live files to the old module (its `run_tool` replaced by a copy of the recorded file) and to the
   new subcommand. It writes `parity.md` (exit codes, defect lines, byte comparison of generated files) and
   `tests/repo_check/parity/r6-268.json`.

## Assumptions

- Inputs are ASCII today; `\w`, `\s`, `strip()` and `lower()` follow ASCII rules (bytes >= 0x80 are treated as word
  characters). A non-ASCII input that changes a verdict would show in the parity run.
- The generated Markdown header and JSON `generator` field keep naming `scripts/ux_inventory.py` (byte-identical
  output requirement); the FAIL hint printed on drift names the new cmake command.
- `ux.inventory_drift` is verified by parity on recorded live runs plus a real run through CTest; the studio tool is
  never started outside CTest or the driver.
- Batch parity under the core preset is not run (governance tests are excluded there), so registering the drift test
  only with Qt is safe.
- The private Python copies in the two outside scripts are reversible lead decisions; they disappear with MG-840/845.

## Known issues

- Comments in src/gui name `scripts/ux_gui_inventory.py` as the reader of literal object names; src/ is outside this
  feature's boundary, so they stay until a src change touches those files (the rules now live in `mg_repo_check ux-gui-inventory`).

- The generated inventory Markdown names a deleted script in its header until a later feature regenerates it with a
  new header (changing it here would break the byte-identity requirement).
