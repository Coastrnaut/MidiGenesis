# Implementation Plan: mg_order reads start labels (CR-08)

**Branch**: `round8/specs` (spec folder `specs/1143-mg-1143-mg-order-reads-start-labels-cr-08`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1143-mg-1143-mg-order-reads-start-labels-cr-08/spec.md`

## Summary

Add a read-only `--recordable` mode to `mg_ledger backlog` (CR-19, `tools/ledger/backlog.cpp`). It computes graph
closure exactly as today (every predecessor passed, plus every enforced later-id edge from `laterIdEdges` in
`tools/ledger/commands.h`, the MG-1001 rule premerge uses), then filters the graph-closed open ids through one versioned
label file, `docs/lab/engineering/backlog/start-labels.tsv`, and the labels opened for the run (`--open-labels`,
default `PRE`). Output is plain text in three sections (open labels, recordable, held), or the same content as JSON with
`--json`. Label-file errors (unknown label, duplicate id, id not in the ledger) exit 1 naming the row. A new CTest
`governance.mg_order_start_labels` runs a `cmake -P` driver over planted fixture roots (`--root`) and the real file.

## Technical Context

**Language/Version**: C++20 (standard library only, the `mg_ledger` portable rule); CMake 3.28 script for the test driver

**Primary Dependencies**: existing `mg_ledger` sources: `json.h` (ledger read), `commands.h` (`laterIdEdges`), `mgid.h` (id order), `backlog.cpp` (arg parser, `out`)

**Storage**: one new versioned text file `docs/lab/engineering/backlog/start-labels.tsv` (UTF-8, tab-separated); the ledger is read, never written

**Testing**: CTest `governance.mg_order_start_labels` (`cmake -P tests/ledger_cpp/start_labels.cmake`), planted fixture roots under `tests/ledger_cpp/start_labels/`; existing `governance.backlog_view` must stay green (page unchanged)

**Target Platform**: Windows x64 of record; Linux and macOS CI (no platform code)

**Project Type**: command-line tooling (ledger tool)

**Performance Goals**: under 2 s on the real ledger (about 1,200 features)

**Constraints**: read-only, no network, deterministic byte-equal output (FR-006); no Qt, no mg_core; no per-id override (FR-008); the generated `backlog.md` page and its `--check` are unchanged

**Scale/Scope**: one new mode in one source file plus a small label reader; one data file; one CTest with about 9 planted cases

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 in the existing `mg_ledger` target; builds on all three CI platforms with no platform seam |
| II Local-first, deterministic | PASS | read-only, offline, sorted output, byte-equal on repeat (SC-004) |
| III Modular, safe integrations | PASS | tooling only; core untouched; no provider |
| IV MIDI correctness | N/A | no MIDI path |
| V Test-first evidence | PASS | planted negatives written with the mode; each refusal case must fail without the label check |
| VI Honest claims | PASS | output names the open labels it used, so no id looks ready by omission |
| VII Provenance, privacy | PASS | no secrets, no personal paths; label reasons are lead text |

No violations; Complexity Tracking empty.

## Project Structure

### Documentation (this feature)

```text
specs/1143-mg-1143-mg-order-reads-start-labels-cr-08/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   └── backlog-recordable.md
└── tasks.md            (speckit-tasks)
```

### Source Code (repository root)

```text
tools/ledger/
├── backlog.h              # command forms gain --recordable [--open-labels LIST] [--json]
├── backlog.cpp            # recordable mode: closure, label filter, three sections
└── start_labels.{h,cpp}   # reads and checks start-labels.tsv (vocabulary, duplicates, unknown ids)
docs/lab/engineering/backlog/
└── start-labels.tsv       # one row per open id, reviewed by the lead
tests/ledger_cpp/
├── CMakeLists.txt         # registers governance.mg_order_start_labels
├── start_labels.cmake     # driver: runs each planted root, compares output, checks exit codes
└── start_labels/          # planted roots (ledger.json + start-labels.tsv + expected output)
```

**Structure Decision**: extend the existing CR-19 command rather than adding a new executable, as steer §6 asks ("through
the backlog view"); a separate reader file keeps `backlog.cpp` readable.

## Phase 0 and Phase 1 outputs

- [research.md](research.md): closure source, label file shape, why not the plan "Start:" text, test layout.
- [data-model.md](data-model.md): label row, label set, recordable and held entries.
- [contracts/backlog-recordable.md](contracts/backlog-recordable.md): command form, output, exit codes.
- [quickstart.md](quickstart.md): validation run.

## Post-design Constitution Check

Re-checked after Phase 1: unchanged, all PASS. The design adds no write path, no network and no platform code.

## Complexity Tracking

None.
