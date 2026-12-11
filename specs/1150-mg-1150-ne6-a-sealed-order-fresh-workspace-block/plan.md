# Implementation Plan: NE6' a, sealed order, fresh workspace, block reservation

**Branch**: `round8/specs` (spec folder `specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block/spec.md`

## Summary

A zero-send pair driver for the study, `mg_evidence ne6` (Qt-free C++ in `tools/evidence/ne6/`):

1. **Sealed order (N1, US1)**: `ne6 check-order` and `ne6 run` read one `mg.ne6_order/1` file, compare its sha256 with
   `--sealed-sha256` (from the protocol or freeze record only), check the format, and run pairs in file order in blocks
   (core/extension 10 pairs, pilot 8, dev s = 8, verification 0); `--resume` continues at the next unstarted pair of
   the same order (`run.json`).
2. **Fresh workspace (N1, US2)**: each cell gets a new empty `cells/<cell_id>/ws`, logged with path and empty-listing
   hash; inputs are staged into it with sha256 in the cell's `reads` list; the cell child runs through MG-1027
   `runBounded` with the workspace as working folder and cache folder; at cell end the workspace is made read-only and
   moved under `<record>/closed/` before the next cell starts.
3. **Block reservation (N2, US3)**: a block start computes mU from its kind (20U, 20U, 16U, 16U_dev, V) and the
   parameter file and makes one MG-1079 journal block-reservation call, which does the per-pot, global and §11
   headroom checks under the journal lock; refusals pass the journal code through as `ne6.block_refused`. Pairs and
   cells reserve nothing. The driver keeps no money state.
4. **Guards**: mock adapter only (`ne6.real_send_blocked`), quiet-window marker file (`ne6.quiet_window`), protected roots
   from the marker file or `protected-roots.txt` (`ne6.protected_path`), all checked before any journal or workspace work.

Design decisions and alternatives: [research.md](research.md). Records: [data-model.md](data-model.md). Interface and
tests: [contracts/ne6-cli.md](contracts/ne6-cli.md). Run guide: [quickstart.md](quickstart.md).

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang/Apple Clang on the development platforms)

**Primary Dependencies**: mg_core (`Json::parseStrict`, `Result`, sha256), the MG-1079 journal API (src/ai, FR-002 as
amended by 003), MG-1027 `mg::platform::runBounded`, MG-1127 mock adapter and transport spy, MG-1134 cell records;
mg_evidence_lib

**Storage**: files only: the order file and parameter file (inputs, read-only), `<record>/run.json`, `blocks.jsonl`,
`cells.jsonl`, `cells/<id>/ws`, `closed/<id>/`; the MG-1079 journal file (written only by the journal API)

**Testing**: CTest label `ne6`: `ne6.reserve_last_2u`, `ne6.block_kinds`, `ne6.cell_workspace`, `ne6.order_resume`,
`ne6.guards`, `ne6.no_second_journal` (tests/evidence/ne6/); regressions `core.budget_journal_faults`, fullsong mock
tests, `-L evidence`, `^(governance|docs)\.`

**Target Platform**: Windows x64 (record); Linux and macOS build and run the same tests (temporary folders, no
platform patch)

**Project Type**: developer and evidence tool (CLI subcommand)

**Performance Goals**: a dry run over 200 pairs < 1 s; the 20-repetition race test < 120 s

**Constraints**: zero sends (B2 open), no key file, no network, Qt-free (`mg_assert_qt_free(mg_evidence)`), integer
micro-USD with overflow checks, no second journal, no run during quiet windows, never touches the frozen bin-root,
freeze worktree, reserve-build binaries or MidiGenesis-out run folders

**Scale/Scope**: about 4-5 h implementation once predecessors land (driver ~600 lines, tests ~500 lines)

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Status |
|-----------|-------|--------|
| I Native toolchains | plain C++20 and CMake in the existing mg_evidence target; no personal paths (protected roots come from the build-token folder's `protected-roots.txt`) | PASS |
| II Offline core | no network, no provider; mg_core unchanged except as MG-1079 delivers it; mg_evidence stays Qt-free | PASS |
| III Safe integrations | mock adapter only while B2 is open; money only through the MG-1079 journal; no resend (send never happens here) | PASS |
| IV MIDI correctness | no MIDI handling here | N/A |
| V Test-first | six CTest cases with negative cases for every refusal code, written before the driver; mock results never reported as real | PASS |
| VI Honest claims | isolation stated as path confinement plus closing, not an OS sandbox (research D6) | PASS |
| VII Privacy | logs hold paths, hashes, ids and amounts only; no key, no Q field | PASS |

Post-design re-check: PASS (no violation; Complexity Tracking empty).

## Project Structure

### Documentation (this feature)

```text
specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block/
├── spec.md
├── plan.md              # this file
├── research.md          # D1-D10
├── data-model.md
├── quickstart.md
├── contracts/ne6-cli.md
├── checklists/
└── tasks.md             # /speckit-tasks
```

### Source Code (repository root)

```text
tools/evidence/ne6/
├── order.h, order.cpp           # mg.ne6_order/1 parse, hash check, block plan
├── params.h, params.cpp         # mg.ne6_params/1 strict parse, block amounts
├── workspace.h, workspace.cpp   # create, empty-listing hash, stage inputs, close and move
├── driver.h, driver.cpp         # run loop: guards, blocks, cells, run.json resume, records
└── commands.cpp                 # `ne6 check-order`, `ne6 run` wiring into the mg_evidence CLI
tools/evidence/CMakeLists.txt    # add the ne6 sources to mg_evidence_lib
tests/evidence/ne6/
├── ne6.cmake                    # the six CTest registrations, label ne6
├── ne6_test.cpp                 # test driver program (cases per contract table)
├── cell_stub.cpp                # test cell child: writes a candidate, tries the prior path, reports reads
└── fixtures/                    # synthetic orders, params, protected-roots lists
tests/evidence/CMakeLists.txt    # include ne6/ne6.cmake
```

**Structure Decision**: one new folder under the existing mg_evidence tool and one test folder; no new executable and
no change to mg_core (the journal API is MG-1079's).

## Dependencies and ordering

- Implement waits for MG-1079 FR-002 (amendment 003), MG-1127 (mock adapter, spy), MG-1134 (cell record) and MG-1027
  to be reported done; specify..tasks proceed now (schedule rule 2).
- MG-1151 (own-PID kill and restart, operator log) builds on this driver; this feature leaves no kill or restart logic
  beyond `--resume` at a pair boundary.
- If the applied MG-1079 API lacks the block-reservation surface of research D2, the gap is raised for the MG-1079
  amendment window; MG-1150 adds no bookkeeping of its own.

## Complexity Tracking

None.
