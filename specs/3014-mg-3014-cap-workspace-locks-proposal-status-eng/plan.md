# Implementation Plan: Proposal decision and change kind shown apart (MG-3014)

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3014-mg-3014-cap-workspace-locks-proposal-status-eng/spec.md`

## Summary

A Qt-free core function `ws::proposalChange(service, base, candidate)` resolves both stored versions with the MG-383
`resolveVersionRef`, compares them with `diffEnvelopes` and classifies the `VersionDiff` into one change kind (notes,
sound, both, other, nothing, unknown) with the counts behind it. `studio proposals list` and `show` keep every existing
field (`state` stays the decision) and add one `change` object per proposal from that one function. The studio window's
proposal list showing the two labels is split off for the studio window slot (MG-3014-gui, see Splits). Nothing is
stored: no schema of a stored record changes, so old records replay unchanged.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: `ws::resolveVersionRef`, `ws::diffEnvelopes` (include/midigenesis/workspace/version_diff.h, MG-383); `loadProposals` and `proposalJson` (src/cli/studio/studio_proposal_records.h, src/cli/studio/studio_proposals.cpp, MG-688)

**Storage**: none (read-only over the existing workspace store)

**Testing**: CTest; one Qt-free check program `proposal_change_check` in tests/cli/studio/reports/ registered through `mg_reports_test` (tests/cli/studio/reports/reports.cmake), on in-memory workspaces with planted proposals

**Target Platform**: Windows x64 (record), Linux x64 and macOS arm64 (build and CI)

**Project Type**: library (mg_core) plus studio CLI command output

**Performance Goals**: two version reads and one diff per listed proposal; a song with 64 proposals lists in well under a second on dev fixtures

**Constraints**: mg_core stays Qt-free and network-free; no provider; no write path is touched; every existing proposal field and refusal code is byte-identical

**Scale/Scope**: one new core header and source file, edits in one CLI file, one test program with three tests

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- I Native toolchains: plain C++20, no platform code. PASS.
- II Local-first, offline, deterministic core: the classifier lives in mg_core, no Qt, no network, sorted deterministic output. PASS.
- III Modular engines, safe optional integrations: no provider, nothing sent. PASS.
- IV Verified MIDI correctness: reads stored versions through the verified content path (resolveVersionRef checks hashes). PASS.
- V/VI Proportionate, honest verification: each criterion has a planted case the test must reject (a collapsed report, a sound-only change classed as notes); "unknown" is reported instead of a guess. PASS.
- VII Provenance and privacy: the report holds ids, counts and field names only, no task text beyond what `list` already shows. PASS.
- Studio 2.0 durable composition: one durable workspace service; read-only; no competing mutable score; no stored field added, so stored projects replay unchanged and a record without the new field takes the old route (the field is computed, never read). Locks and stale-revision refusals are untouched. PASS.

Re-check after Phase 1 design: no violation; Complexity Tracking not needed.

## Project Structure

### Documentation (this feature)

```text
specs/3014-mg-3014-cap-workspace-locks-proposal-status-eng/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/proposal-change.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/proposal_change.h   # ProposalChangeKind, ProposalChange, classifyChange, proposalChange, toJson
src/workspace/proposal_change.cpp                 # classification over VersionDiff; picked up by the MG_CORE_MODULES glob in src/CMakeLists.txt (re-run configure)
src/cli/studio/studio_proposals.cpp               # cmdProposalsList / cmdProposalsShow add "change" per proposal
tests/cli/studio/reports/proposal_change_check.cpp # planted song, oracle and planted-collapse rejection
tests/cli/studio/reports/reports.cmake            # mg_reports_program + three mg_reports_test lines (backlog.mg_3014.*)
tests/governance/gate_core_step/core-step-dropped-tests.tsv  # rows for the three new tests if the core filter drops them
```

**Structure Decision**: the classifier is a pure function of `VersionDiff` (testable without a workspace) plus a thin
reader that resolves the two versions; the CLI only formats. No new command, no new schema literal for stored records;
the `change` object is an additive output field of an existing command (regenerate the interface index only if the
index lists output fields of `studio proposals`; check with `-DMODE=check`).

## Splits

- **MG-3014-gui** (studio window slot): the studio window's proposal list (src/gui/candidate_browser_panel.cpp and the
  composer session view) shows the decision and the change kind as two separate labels from `ws::proposalChange`.
  Proposed as its own id; not part of this feature's tasks.

## Complexity Tracking

None.
