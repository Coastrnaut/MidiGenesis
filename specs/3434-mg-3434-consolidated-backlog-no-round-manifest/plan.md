# Implementation Plan: One consolidated backlog (allocate stops writing round manifests)

**Branch**: `chore/mg-ledger-batch-amend` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3434-mg-3434-consolidated-backlog-no-round-manifest/spec.md`

## Summary

`mg_ledger allocate` (single and `--from-tsv`) stops writing the Round 8 append manifest and the `round8` block. New
ids are declared by a new top-level `backlog` block (first_id, count, plan) that allocate raises. The validator adds
the backlog count to the declared total. Round 8 is closed at MG-1286: `extend --round 8` stops there, the Round 8
manifest is cut back to its first 287 records and the `round8` block to new_count 287. The readme-status check counts
the backlog apart from the last round; README and the generated pages are rewritten.

## Technical Context

**Language/Version**: C++20 (tools/ledger, tools/repo_check), CMake 3.28 test drivers
**Primary Dependencies**: none new (mg_ledger_lib, mg_repo_check)
**Storage**: `.autonomy/ledger.json`, `docs/lab/engineering/backlog/plan.md`, `docs/lab/engineering/rounds/round8/ledger-append.json`
**Testing**: CTest `governance.r8_ledger_backlog`, `governance.ledger_batch`, `governance.r8_ledger_four_digit`,
`governance.r6_readme_status`, `governance.owner_review`, the ledger_cpp label and `^(governance|docs)\.`
**Target Platform**: Windows x64 (record); Linux/macOS build the same portable code
**Project Type**: CLI tool (repository tooling)
**Performance Goals**: allocate keeps one load and one write; a 500-row batch stays under 30 s
**Constraints**: Round 4-6 manifests byte-unchanged; historical ledger records unchanged; Qt-free tooling
**Scale/Scope**: ~3,400 ledger records, 2,148 backlog records when planned (rises with every allocation)

## Constitution Check

- I (native toolchains): portable C++20, no platform branches. Pass.
- V (test-first, evidence): every FR has a CTest case (see tasks); the gate records the feature. Pass.
- VI (honest claims): the Round 8 manifest and README count only real Round 8 work. Pass.
- VII (provenance): historical manifests and records are preserved byte for byte; the cut Round 8 manifest keeps its
  first 287 records unchanged. Pass.
- Qt-free core: no core change. Pass.

## Project Structure

### Documentation (this feature)

```text
specs/3434-mg-3434-consolidated-backlog-no-round-manifest/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/allocate.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tools/ledger/backlog.cpp      allocate single + batch: backlog block, no manifest, no round block
tools/ledger/ledger.cpp       declaredTotal adds backlog.count
tools/ledger/validate.cpp     backlog block well-formedness
tools/ledger/commands.cpp     roundCfg(8): last id capped at MG-1286
tools/ledger/mgid.h           kFourDigitPlanLast
tools/repo_check/checks/claims_docs.cpp   readme-status: backlog apart from the last round
tests/ledger_cpp/planning/{backlog,batch}.cmake   manifest-unchanged cases, backlog block cases
.autonomy/ledger.json, rounds/round8/ledger-append.json, README.md, generated pages
```

**Structure Decision**: changes stay inside the ledger tool, the repo check and their tests.

## Complexity Tracking

None.
