# Implementation Plan: One spend stream per concurrent paid lane (MG-1334)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The registered-run preflight (`checkProfile`, tools/evidence/run_preflight.cpp:257) already requires a paid profile to
name its `lane`, its `key` and a `lane_keys` map (line 303) and replays the lane's spend journal from a copy
(`readSpend`, line 215). It never checks that the journal belongs to that lane, that no other lane's profile names the
same journal, that one key is not mapped to two lanes, or that only one run uses a lane at a time. This feature adds a
`mg_evidence stream` command group (`create`, `show`, `lock-check`, `hold`) in a new tools/evidence/spend_stream.{h,cpp}, a
`stream` step in the preflight's paid branch, and a per-stream run lock (`mg::platform::NamedProcessLock`,
include/midigenesis/core/platform.h:356) taken by `mg_evidence run` (tools/evidence/run.cpp) and `run-all`
(tools/evidence/runall.cpp:304) before anything is written. A stream folder holds `stream.json`, `cap.json` and a fresh
`mg.budget_journal/1` ledger made with `BudgetJournal::create` (include/midigenesis/ai/budget_journal.h:91) whose global
cap equals the approved cap. Profiles without `stream` take the old route with a `stream_unregistered` note.

**Who runs what**: the paid lanes that use streams are owner- or operator-run under approved caps and GOs. Agents
implement and test only the tooling, on planted streams folders with the stand-in CLI; no step sends, reads a key or
spends.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_evidence (`tools/evidence/`: run_preflight, run, runall, commands registry, secret.h
`secretLike`, files.h `atomicWrite`/`readJson`, sealed-path check), mg_core `mg::ai::BudgetJournal`,
`mg::platform::NamedProcessLock`
**Storage**: per stream folder `<streams>/<lane>/`: `stream.json` (`mg.evidence.spend_stream/1`), `cap.json`
(`mg.evidence.stream_cap/1`), `ledger.jsonl` (`mg.budget_journal/1`); nothing in the repository
**Testing**: one cmake-script test `backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg` (tests/evidence/
spend_stream/spend_stream.cmake, registered in tests/evidence/CMakeLists.txt, LABELS evidence) on planted streams and
planted profiles; new preflight cases appended to tests/evidence/run_preflight/run_preflight.cmake (stream_shared_ledger,
stream_key_mismatch, key_fenced, over_stream_cap, stream_unregistered) so `evidence.run_preflight_selftest`
keeps covering the preflight
**Target Platform**: Windows x64 of record; Linux/macOS dev builds (NamedProcessLock has both seams)
**Project Type**: desktop app with a Qt-free core and tools
**Performance Goals**: `stream show` over at most 32 streams reads each ledger from a copy, under 2 s on planted data
**Constraints**: no provider contact, no key or credential read; key labels only (`secretLike` refusal); sealed folders
refused unread; mg_evidence and mg_core stay Qt-free; every new `cmake -P` script starts with
`cmake_minimum_required(VERSION 3.25)`
**Scale/Scope**: about 300 lines (spend_stream.cpp), 60 in run_preflight.cpp, 30 across run.cpp/runall.cpp, one test
script and five preflight cases

## Constitution Check

- I/II Qt-free, offline: tools and core only, no network. PASS
- III Safe optional integrations: no send; reservation before send, no resend and no silent key or provider switch are
  untouched; a stream never lends its key (key fence). PASS
- V Proportionate verification: one planted script plus preflight self-test cases; no live run. PASS
- VI Honest claims: stand-in results never count as model results; the old route is announced with a note. PASS
- VII Privacy: key labels only, never key material; no prompt, response or e-mail in any stream file. PASS
- Paid-run rules (CLAUDE.md per-lane keys, spend caps): the tool authorizes no spend; the cap file records the owner's
  approval words, it does not grant them. PASS

Post-design re-check: PASS (no new dependency; existing preflight cases unchanged; old route kept).

## Project Structure

### Documentation (this feature)

```text
specs/1334-mg-1334-privacy-provider-spend-ledger-operator-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/spend-stream.md
└── checklists/requirements.md, checklists/spend-stream.md
```

### Source Code (repository root)

```text
tools/evidence/spend_stream.h, tools/evidence/spend_stream.cpp   # stream create/show/lock-check; readStream(), streamLockName()
tools/evidence/commands.h, tools/evidence/commands.cpp           # register spendStreamCommand()
tools/evidence/CMakeLists.txt                                   # spend_stream.cpp in mg_evidence_lib
tools/evidence/run_preflight.h, tools/evidence/run_preflight.cpp # "stream" step in checkProfile's paid branch; new codes
tools/evidence/run.cpp                                          # take the stream lock before the output folder; --stream-held
tools/evidence/runall.cpp                                       # take the lock before the plan; pass --stream-held yes to entries
tests/evidence/spend_stream/spend_stream.cmake                  # backlog.cap_0048.ac01_run_concurrent_spend_stream_own_ledg
tests/evidence/run_preflight/run_preflight.cmake               # five new preflight cases (kept-checks.tsv unchanged: it maps kept governance checks, not cases)
tests/evidence/CMakeLists.txt                                   # one add_test row
```

**Structure Decision**: a new small command file beside lane_switch.cpp, the preflight step in the existing paid branch,
and the lock in the two run commands; no new library or program, so no core-step or honesty row is expected (the test
passes on its exit code like `evidence.run_preflight_selftest`). mg_evidence commands are not in the interface index
(it lists studio, CLI, MCP and schema entries); the new schema literals `mg.evidence.spend_stream/1` and
`mg.evidence.stream_cap/1` are checked against the index at implement time.

**Shared with**: tools/evidence/commands.cpp and commands.h are the command registry every mg_evidence id edits (the
experiment-runner siblings MG-1322/1323/1324/1326/1341/1350/1351/1352 add rows there); add one row only.
tools/evidence/run_preflight.cpp, run.cpp and runall.cpp are not planned by any committed sibling (checked
specs/1322..1352 and specs/1374, 1377 on 2026-12-22); MG-1335 (specs/1335-...) adds a different preflight check in the
same file and names this plan. tests/evidence/CMakeLists.txt is shared by every evidence test. No function, command or
test name here is planned by a sibling folder (`stream` group, `readStream`, `streamLockName`, codes `stream_*`,
`key_fenced`, `over_stream_cap`). include/midigenesis/ai/budget_journal.h is read only (`BudgetJournal::create`,
`open`, `readOut`); MG-1336 (`spend-reconcile`, `journalRequestDetails()`) and MG-1338 change that file, this plan does
not. MG-1336's per-lane subtotals can read a stream's `ledger.jsonl` like any lane journal.

## Splits

None needed. A studio-window view of streams is not asked for.

## Complexity Tracking

None.
