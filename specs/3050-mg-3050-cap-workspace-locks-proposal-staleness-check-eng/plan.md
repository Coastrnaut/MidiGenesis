# Implementation Plan: Parts that no longer fit the song around them (MG-3050)

**Branch**: `feat/g-reports` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

`ws::checkProposal(service, candidate, hash)` answers for one waiting proposal whether it is current, fits, stale, in conflict, locked or unknown. It
runs the steps that `studio proposals accept --merge-stale` runs before it writes (stagePromotion, checkStaleCandidate) and stores nothing.
`studio proposals check` lists the answers. `ws::staleParts(merge)` names the parts of a prepared merge that would sound over other chords, another
key or another metre than in the version their notes come from; the one merge report carries them when there are any, and the studio's merge
window shows the same sentence.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the merge window only | **Primary Dependencies**: `stagePromotion`, `stageMerge`,
`checkStaleCandidate` (MG-2169), `mergeActionReport` (MG-690) | **Storage**: none | **Testing**: CTest: Qt-free check program on in-memory
workspaces; the merge window in its existing test | **Target Platform**: Windows x64 first, Linux and macOS build | **Project Type**: library, CLI and
studio window | **Performance Goals**: one staged merge per waiting proposal | **Constraints**: no refusal code or commit path is changed |
**Scale/Scope**: one core file, one command, one optional report field

## Constitution Check

- I Platforms: plain C++20 with no platform code. PASS.
- II Qt-free core: the rules live in mg_core; no Qt, no network. PASS.
- III/IV Honest evidence: the report says what it measured and what it cannot tell; every criterion has a planted case that must be rejected. PASS.
- Workspace: read-only; one durable song, no schema change, locks and the stale-revision refusal untouched. PASS.
- Offline default: no provider, nothing is sent. PASS.
- Re-check after design: no violation; Complexity Tracking is not needed.

## Project Structure

```text
include/midigenesis/workspace/stale_parts.h, src/workspace/stale_parts.cpp   # proposal state, stale parts, sentences, JSON
src/workspace/merge_action.cpp                                               # "stale_parts" in the merge report, only when not empty
src/cli/studio/studio_proposals.cpp                                          # studio proposals check
src/gui/merge_dialog.cpp                                                     # the sentence under the merge summary
tests/cli/studio/reports/stale_parts_check.cpp, tests/cli/studio/reports/reports.cmake   # backlog.mg_3050.*
```

**Structure Decision**: the acceptance command keeps its own code; the check and the acceptance share the two functions that decide.
