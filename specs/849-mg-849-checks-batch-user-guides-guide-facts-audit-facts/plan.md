# Implementation Plan: Checks batch: user guides (guide facts, audit facts, audit fields, song and album guide)

**Branch**: `feat/mg-849-checks-user-guides` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/849-mg-849-checks-batch-user-guides-guide-facts-audit-facts/spec.md`

## Summary

Port four Python guide checks to `mg_repo_check` subcommands (`guide-facts`, `guide-audit-facts`, `audit-fields`,
`song-album-guide`), keep every CTest name and pass expression, move the self-tests into planted cases, start the
product tools of the song and album guide check from a `cmake -P` driver, record old/new parity on the current tree
and every planted fixture, then delete the four scripts in the commit that switches their registrations.

## Technical Context

**Language/Version**: C++20 (MSVC, portable standard library only), CMake 3.25+ script mode, CTest
**Primary Dependencies**: `mg_repo_check` framework (MG-836): `repo_check.h`, `helpers/py_json.h` (MG-845:
code-point helpers, Python `str.split`, `json.loads` with key order), `checks/ux_json.h` (universal-newline reading),
`checks/a11y_text.h` (MG-847: `cells`, `splitNl`); `mg_core` JSON reader only through the framework
**Storage**: files only (guides under docs/guides, sources under src/ and include/, CMake test lists, the MG-642 run
record); driver catalogue files under the test's build folder
**Testing**: CTest names listed in the spec; planted cases run in `--self-test` and in `governance.r6_repo_check_helpers`
**Target Platform**: Windows x64 (MSVC) today; code and CMake are portable
**Project Type**: repository tooling (checks and registrations only; no src/ change)
**Performance Goals**: each test within its old time (song and album guide under 300 s; the others a few seconds)
**Constraints**: Qt-free, offline, no process start in C++, no `cmd`/`powershell`/Win32 in new code or CMake
**Scale/Scope**: 4 scripts (1402 Python lines), 10 CTest names, 45 + 12 + 11 planted defects plus the audit field cases

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: MSVC + CMake presets; code is portable standard C++20 |
| II Offline, deterministic core | Pass: no network, no provider; mg_core untouched (no src/ change) |
| III Modular, safe integrations | Pass: tooling only; the driver starts only product tools built here |
| V Test-first, evidence-backed | Pass: planted self-tests ported with each check; parity before deletion |
| VI Honest quality | Pass: parity measured on real runs of both implementations |
| VII Provenance, privacy | Pass: no credentials; e-mail, profile path and key-shaped text stay detected; evidence paths redacted |

Re-checked after design: no violation.

## Project Structure

### Documentation (this feature)

```text
specs/849-mg-849-checks-batch-user-guides-guide-facts-audit-facts/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cli.md
└── checklists/requirements.md, checklists/build.md
```

### Source Code (repository root)

```text
tools/repo_check/checks/guide_facts.cpp         # guide-facts (was scripts/guide_facts_check.py)
tools/repo_check/checks/guide_audit_facts.cpp   # guide-audit-facts (was scripts/guide_audit_facts_check.py)
tools/repo_check/checks/audit_fields.cpp        # audit-fields (was scripts/audit_fields_doc_check.py)
tools/repo_check/checks/song_album_guide.cpp    # song-album-guide (was scripts/song_album_guide_check.py)
tests/repo_check/batches/r6-273.cmake           # 8 build-independent registrations
tests/repo_check/parity/r6-273.json             # parity record (batch parity input)
tests/repo_check/r6-273/song_album_driver.cmake # starts the product tools, writes catalogue files, runs the check
tests/round5_song_album_guide.cmake             # the 2 tool-driven registrations (same guard as before)
tests/governance/CMakeLists.txt                 # old audit-fields / audit-facts registrations removed
tests/round3_guides.cmake                       # removed (its 4 registrations move to r6-273.cmake)
docs/guides/{ai-composer,developer-architecture,privacy-security,song-and-album}.md  # checker command names
.autonomy/evidence/MG-849/                      # parity.md, ctest-names-*, logs, summary.md
```

**Structure Decision**: one file per subcommand in `tools/repo_check/checks/` (self-registering), one batch list and
one parity record, as the MG-836 framework prescribes.

## Design

1. `guide-facts --guide NAME [--text FILE] [--plant DIR]`, `--self-test`: the GUIDES table (sections, min facts,
   required codes, extra rules, extra mutations) copied verbatim; rules in the same order (section, facts table, file,
   symbol, test, code, required-code, then per line path, link, adr, claim, secret, wording; then the extra rules
   threat/retention or dependency/adr-index). Repository facts: registered test names from every tracked
   `CMakeLists.txt` (framework file list), `tests/*.cmake` and `tests/repo_check/**/*.cmake` (directory walk),
   excluding `build/`, `.claude/`, `out/`, matched with the old two regular expressions, plus `tests/{unit,qt,gui}/
   test_*.cpp` stems; string literals `"[A-Za-z0-9_.-]+"` from every `.cpp/.h/.hpp/.cc/.cxx/.inl` under src/ and
   include/. Link resolution: Python `Path.resolve()` is emulated with `weakly_canonical`; anchors use the old slug
   (`[^\w\- ]` removed, Unicode letters and digits kept as `\w`). The blanket phrase list is the provider privacy
   checker's list, copied (research R2). `--text FILE` checks FILE as the guide text (parity of planted texts);
   `--plant DIR` writes every mutated text as `<guide>-<nn>-<class>.md` (parity). Output and exit codes as before.
2. `guide-audit-facts [--self-test]`: same constants, `section()`/`anchors()`/USD regex, 17 checks in the same order;
   the record is read with `py::loads` and `float()` semantics (`py::Value`, int or float or numeric string accepted,
   KeyError/TypeError/ValueError give the missing-field defect). `--plant DIR` writes each of the 12 mutated input sets
   as a root folder (parity); self-test prints `guide audit facts selftest: all 12 defects detected`.
3. `audit-fields [--self-test]`: `code_lists` (regex over `k[A-Za-z]+Fields ... = {...}` blocks), `doc_lists` (tables
   under `## Recorded fields`), `compare` with Python list repr in messages (`py::reprList`). Self-test: the six
   assert cases; prints `audit_fields_doc_check: self-test OK`.
4. `song-album-guide --catalogue DIR [--guide PATH] [--write] [self-test] [--plant DIR]`: reads the catalogue files
   written by the driver (usage outputs per tool and argument set, tools/list pages of both MCP servers, metric
   registry JSON, preset list, plus each step's exit code and an `error.txt` when the driver failed) and applies the
   same rules (fences, spans, shlex-style command splitting, usage parsing, mg-verify options, steps, policy phrases,
   quality claims, pending ids, generated block rendering with code-point truncation at 160). PENDING_IDS stays
   `("MG-633",)` (MG-636/637/638/641 were already removed by an earlier commit; the prompt's update is a no-op,
   recorded). The CMake driver `tests/repo_check/r6-273/song_album_driver.cmake` runs, each with
   `execute_process(TIMEOUT 120)` in a fresh work folder: `midigenesis` (no args, mgl, judge, listen),
   `midigenesis_ws` (no args, album), both MCP servers with `--help`, `tools/list` over stdio for `midigenesis_mcp
   --quiet --root <dir>` and (after `midigenesis_ws create <dir> --title "guide check"`) for `midigenesis_ws_mcp
   --workspace <dir>`, following `nextCursor` with `string(JSON)` for up to 50 pages, `metric_tool write-docs <dir>`
   and `midigenesis presets`; then `mg_repo_check song-album-guide --root ROOT --catalogue WORK [args]`. A missing
   tool prints `song album guide: tool not found: <path>`; a failed step writes `error.txt` and the check exits 2
   with `song album guide: catalogue unavailable: <reason>`.
5. Registrations: `mg_add_repo_check` for the 8 build-independent tests in `batches/r6-273.cmake` with the old pass
   expressions; the two song and album tests stay in `tests/round5_song_album_guide.cmake` under the same target guard
   (Python no longer required) as `add_test(... cmake -P song_album_driver.cmake)` with TIMEOUT 300, the old pass
   expressions and ENVIRONMENT, and join `MG_REPO_CHECK_REGISTRATIONS`.
6. Parity: a throw-away parity runner under the slot's `out/mg849/` (never committed) runs old and new on the
   current tree and on every planted fixture (guide-facts: 45 planted texts via `--text`; guide-audit-facts: 12
   planted roots via `--root`; audit-fields: current tree, self-test and 4 planted roots; song-album-guide: current
   guide, self-test and 11 planted guides via `--guide`), compares exit code and sorted output lines, and writes
   `parity.md` and `tests/repo_check/parity/r6-273.json` (digest = first 16 hex digits of sha256 of the sorted
   defect lines joined by LF).

## Assumptions

- Python `re` and ECMAScript `std::regex` agree on the patterns used for ASCII input; `\w` in the anchor slug is
  hand-written to keep Unicode letters (Python str semantics). Recommended default; parity runs confirm it.
- `--self-test` is intercepted by `mg_repo_check` and runs the registered planted cases; for `song-album-guide` the
  live-catalogue self-test needs the driver's catalogue, so it is a run mode (`self-test` argument) passed by the
  driver, and the registered planted cases use a small synthetic catalogue (so `governance.r6_repo_check_helpers`
  stays tool-free).
- The blanket privacy phrase list is copied verbatim from `scripts/provider_privacy_check.py` (MG-848 ports that
  checker in parallel and keeps its own copy). Reversible lead decision.
- The comment in `include/midigenesis/ai/audit.h` that names the old script stays (no src/ or include/ change in this
  batch, P2 boundary); the guides name the new subcommand.
- `--write` (regenerate the reference block) is reached through the driver with `-DWRITE=ON`, run by a person.
- Python's `shlex.split(posix=True)` is emulated for the subset in the guide (quotes, backslash escapes, whitespace);
  an unterminated quote gives the same `cannot split` defect.

## Known issues

- MEDIUM (analyze F1): docs/lab inventories, profiles and the RP-172 probe tools (research-owned, historical) still
  name the deleted scripts; FR-007 covers the user guides only.
- LOW (analyze E1): SC-004 (0 outbound connections) holds by construction (no network code, the driver starts only
  local product tools); no separate task.
