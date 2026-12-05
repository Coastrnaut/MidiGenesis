# Implementation Plan: Checks batch: accessibility review, owner walkthrough and screenshot inventory

**Branch**: `feat/mg-847-checks-a11y-walkthrough` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/847-mg-847-checks-batch-accessibility-review-owner-walkthro/spec.md`

## Summary

Port `scripts/accessibility_review_check.py`, `scripts/owner_walkthrough_check.py` and `scripts/screenshot_inventory.py`
to `mg_repo_check` subcommands (`accessibility-review`, `owner-walkthrough`, `screenshot-inventory`), switch their
CTest registrations (tests/governance/CMakeLists.txt, tests/qt/CMakeLists.txt) to the subcommands under the same names
and pass expressions in the batch list `tests/repo_check/batches/r6-271.cmake`, move the process-starting parts of the
screenshot inventory (dry-run plan, native capture) into the CMake driver `tests/repo_check/r6-271/screenshot_driver.cmake`,
fold the scripts' built-in self-tests into planted cases, record parity old vs new on the current tree and on every
planted fixture, then delete the three Python files in the switch commit.

## Technical Context

**Language/Version**: C++20 (MSVC today; portable standard library only), CMake >= 3.25 script mode, CTest

**Primary Dependencies**: MG-836 `mg_repo_check` framework (registry, helpers, `mg_add_repo_check`); MG-844
`checks/ux_json.h` (order-preserving Python-compatible JSON reader/writer) for the screenshot manifest; std::regex
(ECMAScript) for the scripts' regular expressions; a std-only SHA-256 (as in MG-861/863 oracles) and a tiny PNG writer
(stored-deflate zlib, CRC-32, Adler-32) for the synthetic self-test captures

**Storage**: files only (two Markdown documents, records folder, screenshot manifests and PNGs)

**Testing**: CTest; planted self-tests inside the subcommands (`--self-test` / `self-test` mode); `cmake -P` driver for
`ux.screenshot_inventory_plan`

**Target Platform**: Windows x64 now; code must stay portable (no Windows-only API)

**Project Type**: repository tooling (one CLI program)

**Performance Goals**: each check under 10 s on the current tree; plan test within its 600 s timeout

**Constraints**: Qt-free, offline, no process start from C++, no `cmd`/`powershell`, same defect lines

**Scale/Scope**: about 1,450 lines of Python; no separate harness exists for these scripts (checked: `git grep` over
tests/ finds only the CMake registrations)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change) |
| III Modular, safe integrations | Pass: tooling only |
| V Test-first, evidence-backed | Pass: planted self-tests ported with each check; parity before deletion |
| VI Honest quality | Pass: parity measured on real runs of both tools |
| VII Provenance, privacy | Pass: no credentials; privacy defects (e-mail, profile path) keep being detected; evidence paths redacted |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/847-mg-847-checks-batch-accessibility-review-owner-walkthro/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/
├── accessibility_review.cpp     # accessibility-review (MG-540 rules, 16 planted cases)
├── owner_walkthrough.cpp        # owner-walkthrough (MG-569 rules, 15 planted cases)
├── screenshot_inventory.cpp     # screenshot-inventory build|check|plan-check|self-test (11 planted cases)
├── a11y_text.h / a11y_text.cpp  # Python-like helpers shared by this batch: sentence split, sections(), table_rows()
└── shot_util.h / shot_util.cpp  # std-only SHA-256 and the tiny PNG writer of the self-test
tests/repo_check/batches/r6-271.cmake        # the seven registrations
tests/repo_check/parity/r6-271.json          # verdicts old vs new
tests/repo_check/r6-271/screenshot_driver.cmake  # plan-run (CTest, offscreen) and capture (manual) modes
tests/governance/CMakeLists.txt  # four Python registrations removed (pointer comment)
tests/qt/CMakeLists.txt          # three Python registrations removed (pointer comment)
scripts/accessibility_claims_check.py, scripts/round4_accessibility_gate_check.py  # private copy of CLAIMS/NEG_RE
docs (accessibility-review.md, owner-walkthrough.md, records/README.md, round4/screenshots.md): command names updated
```

**Structure Decision**: one check file per script, as the MG-836 framework requires; shared Python-compatibility code
reuses MG-844's ux_json and adds only what is missing.

## Design

1. `accessibility-review [--root DIR] [--self-test]`: the same constants (sections, scripts, fields, record fields,
   claim and forbidden patterns, negation, e-mail and profile regexes) and the same order of checks as the script.
   Python `re.split(r"(?<=[.!?])\s+|\n")` (lookbehind, not in ECMAScript) is implemented by hand. Records glob
   `records/*.md` starting with NR/HC, sorted. Exit 0/1/2, lines `ERROR <file>: ...`, summary
   `accessibility review: OK (8 scripts, N expected announcements, L limitations, R records)`. Self-test: 16 planted
   documents in a temp tree under the build/temp dir, plus the clean copy; prints
   `accessibility review selftest: all 16 defects detected`.
2. `owner-walkthrough [--root DIR] [--self-test]`: same rules (parts, items, references resolved relative to the
   document folder, status, feedback rows, forbidden patterns case-insensitive, Part D guide link). Self-test mirrors
   every link and path target as an empty file and plants 15 defects; prints
   `owner_walkthrough_check self-test: OK (15 planted defects detected)`.
3. `screenshot-inventory build|check|plan-check|self-test`: manifest JSON read and written with ux_json (insertion
   order, `indent=2, ensure_ascii=False`), REASONS/R4_REASONS/UNHOSTED_PANELS tables copied verbatim, SHA-256 of files,
   `PATH_LEAK` check on the raw manifest text. `build` refuses a dry-run plan and hash mismatches exactly as before
   (Python `sys.exit(msg)` prints msg to stderr and exits 1). Self-test builds the synthetic capture with the tiny PNG
   writer and runs the 9 manifest and 2 plan defects.
4. CMake driver `screenshot_driver.cmake`: `MODE=plan-run` removes and recreates OUT, runs
   `<tool> screenshot_inventory --out OUT --dry-run --round4-only --timeout-s 540` with `QT_QPA_PLATFORM=offscreen` and
   `execute_process(TIMEOUT 580)`, prints the tail of the output and `tool exit=<rc>`, then runs
   `mg_repo_check screenshot-inventory plan-check --plan OUT/plan.json`. `MODE=capture` (a person runs it on purpose,
   never a CTest) uses `QT_QPA_PLATFORM=windows`, neutral TMP/TEMP and pick folders under build/screenshot-scratch,
   a timeout of at most 900 s, and writes `capture-run.json` (`exit`, `registry_changed_and_restored: []`, last 20
   output lines) with `string(JSON)`.
5. Registrations: `mg_add_repo_check` for the four governance tests and the two screenshot checks (the latter inside
   `if(MIDIGENESIS_BUILD_QT)` as before), `add_test` + driver for `ux.screenshot_inventory_plan` with the same
   properties (RUN_SERIAL, TIMEOUT 600, PASS_REGULAR_EXPRESSION, ENVIRONMENT), recorded in
   `MG_REPO_CHECK_REGISTRATIONS`.

## Assumptions

- Python `re` and ECMAScript regex agree on the patterns used (character classes, `\b`, alternation, `(?:...)`) for
  ASCII input; the only lookbehind (sentence split) is hand-written. Recommended default; parity runs confirm it.
- The `screenshot-inventory` options keep the Python names; the `capture` and `plan-run` modes move to the CMake driver
  because they start processes (FR-004); `--tool/--program/--raw/--out/--timeout` become driver `-D` variables.
- The Python checks outside this batch (accessibility claims MG-848, Round 4 accessibility gate MG-855) receive a
  private verbatim copy of `CLAIMS` and `NEG_RE` (reversible; their batches port them later).
- The capture registry snapshot (`reg` calls) is dropped as not portable; the tool isolates all settings in temporary
  INI files (manifest `isolation` field), so nothing is lost in practice. Reversible lead decision.
- The `governance.owner_walkthrough_negative` and `governance.accessibility_review_negative` tests use
  `mg_add_repo_check ... ARGS --self-test`, so the framework's own self-test runner prints its summary; the check's
  self-test function prints the historical line itself so the old pass expressions still match.

## Known issues

- LOW (analyze U1): `screenshot-inventory self-test` is a mode; its cases are also registered as the check's
  selfTest so governance.r6_repo_check_helpers runs them; kept fast (synthetic 6x4 PNGs).
- LOW (implement): the manifest `generator` string and the evidence README template written by
  `screenshot-inventory build` still name `scripts/screenshot_inventory.py`, kept verbatim so a rebuilt manifest is
  byte-identical to the committed MG-302/MG-609 manifests (parity build cases); a later MG may change the string with
  a version note.
- LOW (implement): the capture driver mode drops the old registry snapshot/restore step (no Win32 or reg calls are
  allowed); it records `registry_changed_and_restored: []`, uses scratch TMP/TEMP and unsets the developer API key
  variable. Capture is an owner-run tool, never registered in CTest; CTest runs only the offscreen plan run.
- LOW (implement): manifest parity compares the manifest bytes with LF newlines (the Python writer used the platform
  newline on Windows); the C++ writer always writes LF.
