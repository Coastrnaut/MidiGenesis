# Implementation Plan: A proposal can still be merged after an earlier tempo change (MG-4156)

**Branch**: `fix/draft-merge-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/4156-mg-4156-stale-merge-after-tempo-change/spec.md`

## Summary

The MG-2169 stale rule (`checkStaleCandidate`, src/workspace/stale_edit.cpp:197) asks the MG-1238 context rule
(`contextFindings`, src/workspace/stale_proposal.cpp:118) whether anything the proposal was made around changed. That rule
compares, for every bar from the first to the proposal's last, the metre together with the tempo at the bar's start and
the tempo changes inside it (`timeAtBar`, stale_proposal.cpp:58, used at :137). So one tempo change anywhere before the
proposal's last bar makes every later bar differ, and the proposal is refused as "meter".

The fix stays in the MG-2169 rule and leaves the MG-1238 rule as it is:

1. `checkStaleCandidate` compares the common version with the head **given the common version's tempo** (the head's
   metre, key, chords, form and notes, with the tempo list and the declared flag of the common version). A tempo change
   therefore never makes a finding; a metre change still does, and its message names only the metre.
2. After the context check, when the proposal and the head both changed the tempo since the common version, to different
   values, `checkStaleCandidate` returns `ws.merge.conflicts`: "the song and the proposal both changed the tempo (the song
   100 bpm, the proposal 90 bpm); to keep the song's tempo, accept the proposal on the newest version of the song; to take the
   proposal's, accept it the same way and then change the song's tempo to it" (reader's finding 2026-12-22: the merge window has no tempo
   choice, so "choose in the studio" named nothing a person can do).
3. `checkProposal` (src/workspace/stale_parts.cpp:63) shows that refusal as state `conflict` (not `stale`).
4. `studio proposals accept` (src/cli/studio/studio_proposals.cpp:150): when `--merge-stale` was not given and the merge's
   common version is not the head (`ancestor_revision` differs from `target.revision` in the report), the answer carries
   `stale_check` = {status `skipped`, `proposal_base`, `head`, `note`}. The schema's enum gains `skipped` and `note`.

The merge itself (selective_merge.cpp, MG-3563) already keeps the head's tempo when only the head changed it, takes the
proposal's when only the proposal changed it, and names "tempo" `both_changed` otherwise; nothing changes there.
merge_action.cpp is not touched (agreed with a5fff, MG-4159).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (Qt-free); the studio CLI (`midigenesis_ws studio ...`) for the command door
**Storage**: the workspace store (MemoryWorkspaceStore in tests)
**Testing**: CTest; Qt-free standalone checks linked into `mg_core_tests`
**Target Platform**: Windows x64 (runs of record), Linux and macOS development
**Project Type**: desktop application with a CLI and a Qt-free core
**Performance Goals**: none new (one copy of the head's time map per check)
**Constraints**: mg_core never links Qt; no MGL schema or grammar change; MG-1238 rule unchanged; merge_action.cpp unchanged
**Scale/Scope**: three source files, two existing tests adjusted, one new test

## Constitution Check

- Qt-free core (Principle I/III): the change is in src/workspace (mg_core); no Qt include. PASS.
- Offline default, no provider: the tests use the mock provider of the roles check and planted songs. PASS.
- Locks and transactional changes: the accept still commits through the merge action; refusals store nothing. PASS.
- Preserve fixture hashes / version changes explicitly: no fixture hash changes; the one MG-2169 test expectation that
  changes (a tempo change inside the proposal's bars) is named in the spec and in tasks. PASS.
- Spec Kit for MG ids: full flow in this folder. PASS.

## Project Structure

### Documentation (this feature)

```text
specs/4156-mg-4156-stale-merge-after-tempo-change/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/stale-tempo.md
└── tasks.md
```

### Source Code (repository root)

```text
src/workspace/stale_edit.cpp                 # checkStaleCandidate: tempo-neutral context, tempo clash
include/midigenesis/workspace/stale_edit.h   # header comment of checkStaleCandidate
src/workspace/stale_parts.cpp                # checkProposal: ws.merge.conflicts -> state conflict
src/cli/studio/studio_proposals.cpp          # stale_check skipped; schema enum
tests/core_standalone/mg4156_stale_tempo_check.cpp   # new: rule, planted fault, checkProposal through a service
tests/workspace/stale_edit/stale_candidate_check.cpp # MG-2169 line for a tempo change inside the bars: now a merge
tests/cli/studio/roles/roles_check.cpp       # command door: tempo merged, tempo clash, skipped
tests/merge_faults_r7.cmake                  # registration
```

**Structure Decision**: the rule lives where MG-2169 put it; the CLI only reports.

## Doors

| Door | Path | Test |
|------|------|------|
| `studio proposals accept --merge-stale` | studio_proposals.cpp:192 -> checkStaleCandidate | roles_check merge_stale (tempo cases) |
| `studio proposals check` | studio_proposals.cpp:115 -> checkProposal -> checkStaleCandidate | mg4156_stale_tempo_check (checkProposal) |
| `studio proposals accept` with the head id | studio_proposals.cpp -> runMergeAction | roles_check merge_stale ("skipped") |

## Complexity Tracking

None.
