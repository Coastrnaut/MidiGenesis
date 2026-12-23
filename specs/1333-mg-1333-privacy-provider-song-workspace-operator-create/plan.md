# Implementation Plan: Paid block end check (MG-1333)

**Branch**: `feat/spec-ahead-1` (spec ahead; a build agent implements later) | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1333-mg-1333-privacy-provider-song-workspace-operator-create/spec.md`

## Summary

A factory run folder (the paid batch block) already holds everything the research end check needs: the plan
`run.json` (`mg.factory.run/1`, written by `planRun`, src/ai/factory/factory_run.cpp:183: `label`, `arm`, `cells[]` with
`number`, `seed`, `brief_sha256`, `request_sha256`, `pilot`), one `record.json` per attempt
(`mg.factory.attempt/1`, written before the send and rewritten after it, factory_run.cpp:703-790: `label`,
`route_assigned`, `route_actual`, `route_match`, `mock`, `cell`, `seed`, `attempt`, `state`, `request_sha256`,
`route_identity`, `reply_sha256`, `joined.sha256`, `model_served`, `model_pinned`, `run_id`), the recovery files of
`recoverSending` (factory_watch.cpp:184), the runner's `status.tsv` (`writeStatusTsv`, factory_watch.cpp:214) and
`events.log` (`appendEvent`, factory_watch.cpp:207). A new Qt-free function `blockEndCheck(runDir)` reads these files
only, computes the four checks of the spec (options, attempts, model_pin, artifacts) independently of the runner's own
summary and returns an `mg.factory.endcheck/1` report. A new CLI row `midigenesis factory endcheck --run DIR [--out FILE]`
prints it. Nothing in the block is written, the runner lock is only read (`runnerAlive`, factory_watch.cpp:177), and
nothing is sent.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev builds)
**Primary Dependencies**: mg_core factory code (`include/midigenesis/ai/factory.h`, src/ai/factory/factory_run.cpp,
factory_watch.cpp, factory_cells.cpp), `sha256File` (include/midigenesis/core/project.h:43), `Json`; the CLI row in
src/cli/factory_batch_cli.cpp (`runFactoryCommand`, line 198; `isFactoryBatchCommand`, line 449)
**Storage**: none new; reads the run folder only. The report goes to stdout and optionally to `--out FILE` outside the block
**Testing**: new program `factory_endcheck_check` (tests/core_standalone/factory_endcheck_check.cpp), registered in
tests/privacy_provider.cmake as `backlog.cap_0047.ac01_automate_paid_block_end_check`; it builds wholly synthetic blocks
with `runFactory` over `makeMockRoute` (as tests/core_standalone/factory_run_check.cpp:495 does) and plants the faults by
editing copies; CLI test `cli.factory_endcheck` (tests/cli/factory_endcheck.cmake, pattern of tests/cli/factory_cells.cmake)
for usage, exit codes and the `--out` refusal
**Target Platform**: Windows x64 of record; Linux/macOS dev builds
**Project Type**: desktop app with a Qt-free core and a CLI
**Performance Goals**: a 300-cell block checked in under 10 s on the record machine (hashing only small reply files)
**Constraints**: mg_core stays Qt-free and network-free; hash-only (reply, joined and brief bytes are hashed, never
parsed or printed); no write in the block folder; zero outbound connections in tests (mock route only); mocks never
count as real models (the report states route mock)
**Scale/Scope**: about 250 lines (new src/ai/factory/factory_endcheck.cpp), one header block, one CLI row, two tests

**Shared with**: include/midigenesis/ai/factory.h and src/cli/factory_batch_cli.cpp are shared with MG-1373 (recovery of
an output written before the record, same spec-ahead batch): MG-1373 adds the output receipt (`reply-receipt.json`) and a
recovery state; this check reads a recovered attempt like any ended attempt and hashes its reply against the receipt's
hash when the record has none (see research.md R5). No function, command or test name is planned twice. No sibling
spend-ledger folder (MG-1314, 1334..1338, 1374..1378) was committed when this plan was written.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: C++/CMake only, no new tool or script language. PASS
- II Local-first, offline core: the check lives in mg_core, uses files only, no Qt, no network. PASS
- III Safe optional integrations: nothing is sent, reserved, retried or switched; no consent needed because nothing
  leaves the machine. PASS
- V Proportionate, honest verification: one focused core test with five planted faults plus one CLI test; synthetic
  mock blocks are labelled as such and never count as real model evidence. PASS
- VI No unsupported claims: the report says which checks ran on which files; K06-K09 and K13 are named as not covered. PASS
- VII Privacy: the report carries hashes, codes, cell numbers and counts only; no brief, reply or song text; paths are
  relative to the block; a path leaving the block or naming a holdout folder is refused, never hashed. PASS
- Studio 2.0: no workspace write; stored records replay unchanged; missing fields take the old route. PASS

Post-design re-check: PASS (no new dependency, no schema change to existing records, no golden rewritten).

## Project Structure

### Documentation (this feature)

```text
specs/1333-mg-1333-privacy-provider-song-workspace-operator-create/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/endcheck.md
└── checklists/requirements.md, checklists/endcheck.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h            # kEndCheckSchema, struct EndCheck..., blockEndCheck(), endCheckJson()
src/ai/factory/factory_endcheck.cpp         # the four checks (new file; src/CMakeLists.txt globs src/ai, so re-run the configure preset)
src/cli/factory_batch_cli.cpp               # `factory endcheck --run DIR [--out FILE]`; "endcheck" added to isFactoryBatchCommand
tests/core_standalone/factory_endcheck_check.cpp   # backlog.cap_0047.ac01_automate_paid_block_end_check
tests/privacy_provider.cmake                # registers the core test
tests/cli/factory_endcheck.cmake, tests/cli/CMakeLists.txt   # cli.factory_endcheck
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # row for cli.factory_endcheck if the core filter drops it
tests/resources/generated/reference/interfaces/interface-index.json   # regenerated: new CLI command and schema literal
```

**Structure Decision**: one new source file beside the other factory files and one CLI row; no new library, no GUI.

## Splits

- None needed for the core feature (estimated about 3 h). A studio view of the report would be a GUI split for the studio
  window slot (src/gui/factory_ask_view.cpp) and needs a new id; it is not planned here.

## Complexity Tracking

None.
