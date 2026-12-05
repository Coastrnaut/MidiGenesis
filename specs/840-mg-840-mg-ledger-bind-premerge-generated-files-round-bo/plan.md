# Implementation Plan: mg_ledger bind, premerge, generated files, round bootstrap and the cutover

**Branch**: `feat/mg-840-ledger-cpp-part4` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/840-mg-840-mg-ledger-bind-premerge-generated-files-round-bo/spec.md`

## Summary

Add four command families to the portable C++20 program `mg_ledger` (tools/ledger, MG-837..839): `bind` (port of
scripts/speckit_feature.py), `premerge check|order|frozen` (port of scripts/premerge_check.py), `generated-files
list|check` (port of scripts/generated_files.py with the UX inventory Markdown renderer of scripts/ux_inventory.py) and
`round bootstrap map|plan-section|dry-run` / `round amend map|section|apply|dry-run` (port of scripts/round6_bootstrap.py,
with the `amend-round6` ledger step it drives). Each is checked byte for byte against its Python tool on scratch copies
by `cmake -P` differential drivers, the R6-250 tests and governance.round6_bootstrap / governance.ledger_extend_negative
keep their names but run on mg_ledger, and the docs (CLAUDE.md ledger lines, CONTRIBUTING.md, docs/guides/build.md)
name the mg_ledger commands. Python files are deleted only after parity and only where no kept caller remains.

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only), CMake 3.28+ scripts (`cmake -P`), CTest
**Primary Dependencies**: none beyond the existing mg_ledger library (ordered JSON, Python formatting helpers, git
through `popen` in process.cpp); git on PATH; Python 3 only as the reference oracle in differential tests and for the
Spec Kit template scripts that `bind` starts (`.specify/` is Spec Kit's own code and stays Python)
**Storage**: files: `.autonomy/ledger.json`, plan documents, `docs/lab/engineering/rounds/round6/id-map.json`,
`docs/lab/round6/ledger-proposal.json`, the UX inventory pair, spec directories (all read, or written on copies)
**Testing**: CTest; `cmake -P` drivers under tests/ledger_cpp/ and tests/r6/process/; planted git repositories built
by the drivers in the build tree's scratch directories
**Target Platform**: Windows x64 (presets windows-msvc); the code is portable by rule
**Project Type**: developer tooling (CLI) inside the repository; never installed
**Performance Goals**: `mg_ledger premerge check` under 10 s on a clean branch of this repository (one
`git cat-file --batch-check` call, as the Python tool)
**Constraints**: byte-identical stdout/stderr text and written files versus the Python tools (premerge elapsed seconds
masked); no windows.h, Win32, COM, .NET, `cmd` or `powershell` in new code or CMake; Qt-free; offline; never writes
the live ledger, real reports or real specs in tests
**Scale/Scope**: ~2,500 C++ lines, ~10 CMake driver files; 7 named tests (6 kept names, 1 new)

## Constitution Check

| Principle | Status |
|---|---|
| I. Native Windows toolchain (MSVC + CMake presets) | Pass: built by the existing presets; portable C++20 per owner rule |
| II. Local-first, offline, deterministic core | Pass: offline, no provider, 0 USD; mg_core untouched (tools/ledger links neither Qt nor mg_core) |
| III. Modular engines, safe optional integrations | Pass: no product change |
| IV. Verified MIDI correctness | n/a |
| V. Test-first, evidence-backed | Pass: differential and planted tests written before each command (they fail on the missing command), evidence under .autonomy/evidence/MG-840/ |
| VI. Honest, measurable quality | Pass: parity table records both verdicts per case, kept files named with reasons |
| VII. Provenance, privacy, license | Pass: MIT kept, no attribution, no credentials touched |

Re-check after design: unchanged (no violations; Complexity Tracking empty).

## Design

### Commands (contract: [contracts/cli.md](contracts/cli.md))

1. `mg_ledger [--root DIR] bind MG-NNN` — tools/ledger/bind.{h,cpp}. Looks the id up in the ledger (MG_LEDGER_PATH
   honoured as in ledger.py), else in the plan files (active autocreator.md, then
   `docs/lab/engineering/rounds/round*/round*-plan.md` sorted) with the same two regexes; prints the same lines; starts
   `.specify/scripts/python/create_new_feature.py`, `setup_plan.py`, `setup_tasks.py` with the Python interpreter from
   `MG_PYTHON` or `python` on PATH (Spec Kit's own scripts), writes `.specify/feature.json` and `started.json` in
   Python's `json.dumps(indent=2)` form; `MG_LEDGER_NOW` fixes the start time for differential tests only.
2. `mg_ledger premerge check|order|frozen ...` — tools/ledger/premerge.{h,cpp}, reusing the frozen-findings code of
   commands.cpp. Same argparse surface as premerge_check.py (`--repo`, `--branch`, `--base`, `--ledger-ref`,
   `--ledger`, repeated `--feature`, `--all`, `--from`, `--json`, `--rev`, branch list); error lines keep the
   `premerge_check: ERROR` prefix (the verdict text is the contract; plan A4). Elapsed seconds from std::chrono.
   Accepts the slot script's hook arguments unchanged: `check --repo <slot> --branch HEAD --base <BASE> [--feature MG-NNN]`.
3. `mg_ledger [--root DIR] generated-files list|check [--root DIR] [--all]` — tools/ledger/generated.{h,cpp} plus
   ux_render.{h,cpp} (port of ux_inventory.render_md). `--all` runs the ledger-derived checks in process (MG-839's
   evidence/owner-review check functions) instead of starting Python. `list` names `mg_ledger evidence` and
   `mg_ledger owner-review --write` as the regeneration commands of the ledger-derived pages (the one intended text
   difference from the Python list, recorded in parity.md).
4. `mg_ledger [--root DIR] round bootstrap map|plan-section|dry-run` and `round amend map|section|apply|dry-run` —
   tools/ledger/round.{h,cpp}: proposal mapping, plan-section rendering, amendment resolution and application, the id
   map writer in Python's `json.dumps(indent=2)` form (ensure_ascii escaping), and the dry runs that apply the Round 6
   extend (existing cmdExtend machinery) or the `amend-round6` step (ported here as `mg_ledger amend-round6`, same
   output as `ledger.py amend-round6`) to copies, then validate in process. The AMENDMENTS table is data in round.cpp,
   equal to round6_bootstrap.AMENDMENTS; a governance check compares the two while both exist.

### Tests

| CTest name | Driver | What it checks |
|---|---|---|
| governance.r6_ledger_cpp_bind_diff (new) | tests/ledger_cpp/bind_diff.cmake | bind vs speckit_feature.py on scratch copies: ledger hit, plan fallback, unknown id (exit 2), existing started.json |
| governance.r6_premerge_freshness | tests/r6/process/premerge_freshness.cmake | the planted cases of test_premerge_freshness.py on mg_ledger premerge, the historical replay, the < 10 s timing, and the slot release refusal through cmake/agent_slot.cmake with `PREMERGE_COMMAND=<mg_ledger>;premerge`; with Python present each planted case also runs premerge_check.py and compares stdout (seconds masked) |
| governance.r6_merge_order | tests/r6/process/merge_order.cmake | golden-last order and generated paths, both tools |
| governance.r6_spec_frozen_at_gate (kept name, switched) | tests/r6/process/spec_frozen.cmake | FROZEN-DRIFT, AMENDMENT-UNREFERENCED, NO-REVISION, wording-note acceptance |
| governance.r6_ledger_lint | tests/r6/process/ledger_lint.cmake | the planted transitions of test_ledger_lint.py on `mg_ledger lint` |
| governance.r6_generated_files_regenerated | tests/r6/process/generated_files.cmake | OK on the repository, drift/missing on copies, render equal to the Python renderer |
| governance.round6_bootstrap | tests/ledger_cpp/round_diff.cmake | every round bootstrap/amend command vs round6_bootstrap.py on copies, refusals included, written files compared |
| governance.ledger_extend_negative | tests/scripts/test_ledger_extend.py (kept while ledger.py stays) with its binding cases run on `mg_ledger bind` (MG_LEDGER env) | extend refusals (ledger.py, kept) and bind-from-plan (mg_ledger) |

All drivers take `-DMG_LEDGER=$<TARGET_FILE:mg_ledger>`, `-DPYTHON=...` (optional: without Python the comparison part
is skipped and the mg_ledger verdicts are still checked against the expected values), `-DREPO`, `-DSCRATCH` under the
build tree. Registration: literal `add_test(NAME ...)` lines so the static test-name readers see them.

### Scenario to test map

| Spec scenario | Test |
|---|---|
| US1 1-4 | governance.r6_ledger_cpp_bind_diff (cases ledger_hit, plan_fallback, unknown_id, started_kept); US1 2 also governance.ledger_extend_negative (BindingTest) |
| US2 1, 2, 3, 6, 7 | governance.r6_premerge_freshness (planted cases, replay, timing, usage errors, both-tool comparison) |
| US2 4 | governance.r6_merge_order |
| US2 5 | governance.r6_spec_frozen_at_gate and governance.r6_ledger_lint (lint runs the frozen rule) |
| US3 1-4 | governance.r6_generated_files_regenerated |
| US4 1-4 | governance.round6_bootstrap |
| US5 1, 3 | governance.r6_ledger_cpp_bind_diff, step `cutover_docs`: CLAUDE.md ledger/evidence/owner-review/binding lines name no `scripts/` file; CLAUDE.md, CONTRIBUTING.md and docs/guides/build.md name no deleted file |
| US5 2 | ctest name lists before/after (.autonomy/evidence/MG-840/ctest-names-*.txt, diff in parity.md) |
| US5 4 | every differential driver fails on a difference; the MG-837 harness self-test governance.r6_ledger_cpp_negative stays green |

### Cutover

- CLAUDE.md engineering lines 4, 5 and the Spec Kit binding line: `mg_ledger validate`, `mg_ledger evidence`,
  `mg_ledger owner-review --write`, `mg_ledger bind MG-XXX`, with the binary path
  `build/windows-msvc/Release/mg_ledger.exe` (built by the Release build or
  `cmake --build --preset windows-msvc-release --target mg_ledger`). Command names only, no rule wording change (Q1).
- CONTRIBUTING.md and docs/guides/build.md: the same commands; the docs.* checks asserting those strings change in the
  same commit.
- Deleted after parity: scripts/generated_files.py and the folded harnesses tests/r6/process/test_premerge_freshness.py,
  test_merge_order.py, test_spec_frozen.py, test_ledger_lint.py, test_generated_files.py, tests/scripts/test_round6_bootstrap.py
  (planted.py goes when no Python harness uses it).
- `ctest -N` name lists before/after recorded in .autonomy/evidence/MG-840/ctest-names-{before,after}.txt and the diff.

## Files

tools/ledger/{bind,premerge,generated,ux_render,round,part4_cli}.{h,cpp}, tools/ledger/main.cpp, tools/ledger/CMakeLists.txt;
tests/ledger_cpp/{bind_diff,round_diff}.cmake and fixtures, tests/ledger_cpp/CMakeLists.txt; tests/r6/process/*.cmake;
tests/governance/CMakeLists.txt (registrations only); tests/scripts/test_ledger_extend.py (binding cases);
CLAUDE.md, CONTRIBUTING.md, docs/guides/build.md; the deleted Python files above. No src/ change.

## Data and fixtures

Copies of the real ledger, plan documents, proposal and id map in scratch directories; the R6-250 planted git
repositories rebuilt by the drivers; an amendment fixture (id map and plans before the cpptools amendment, taken from
git history with `git show <rev>:<path>`).

## Evidence

`.autonomy/evidence/MG-840/ledger-diff.md` (differential case table per command), `parity.md` (both verdicts per
planted case and on the real tree, deleted and kept files with reasons), `ctest-names-before.txt`,
`ctest-names-after.txt`, test logs with command, exit code, sha256 and revision.

## Assumptions

- A1 (reversible lead decision): scripts/ledger.py stays. It is imported by kept checks (final_reconcile.py,
  handoff_check.py, release_readiness.py, research_check.py, round6_migration_check.py), is the reference oracle of
  every MG-837..840 differential test, and has commands not yet ported (init, summary, current, real, amend-round4).
  Its CLAUDE.md, CONTRIBUTING.md and build guide lines move to mg_ledger; deleting the file goes to the scripts close
  feature after those importers are ported or retired.
- A2 (reversible lead decision): scripts/round6_bootstrap.py stays: governance.round6_migration imports it through
  round6_migration_check.py. Its command-line role moves to `mg_ledger round`.
- A3 (reversible lead decision, live process): scripts/speckit_feature.py and scripts/premerge_check.py stay until
  the lead switches the live callers outside this feature's files: the agent brief and the research-owned
  docs/lab/round6/prompts.md Step 0 (`python -I scripts/speckit_feature.py`) and scripts/agent_slot.ps1 -Check/-Release
  (calls premerge_check.py; MG-842's cmake/agent_slot.cmake default hook as well). The switch steps are in
  .autonomy/evidence/MG-840/switch.md; their tests already run mg_ledger, the Python files remain only as callers' targets and diff
  oracles.
- A4: Message prefixes such as `premerge_check:` and `generated_files check:` are part of the compared verdict text and
  are kept unchanged.
- A5: Option parsing follows argparse for the documented spellings; prefix abbreviations are not reproduced (as MG-838).
- A6: `bind` starts Spec Kit's Python template scripts; `.specify/` is Spec Kit's own code, outside the scripts close rule.

## Known issues

- K1 (MEDIUM, deviation from the R6-264 prompt): scripts/ledger.py, scripts/round6_bootstrap.py, scripts/speckit_feature.py
  and scripts/premerge_check.py are not deleted here (A1-A3); their command-line roles and docs move to mg_ledger and the
  lead's switch steps are in .autonomy/evidence/MG-840/switch.md.
- K2 (LOW): tasks T004 is conditional on what pyjson already provides.

## Project Structure

### Documentation (this feature)

```text
specs/840-mg-840-mg-ledger-bind-premerge-generated-files-round-bo/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/cli.md
├── checklists/ (requirements.md, build.md)
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/        mg_ledger sources (new: bind, premerge, generated, ux_render, round, part4_cli)
tests/ledger_cpp/    differential drivers and fixtures
tests/r6/process/    R6-250 planted-repository drivers (cmake -P)
```

**Structure Decision**: extend the existing tools/ledger program and its test folders; no new target.

## Complexity Tracking

None.
