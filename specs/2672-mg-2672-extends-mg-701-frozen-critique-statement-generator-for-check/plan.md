# Implementation Plan: Unlocatable critique rounds carry no bar (MG-2672)

**Branch**: `feat/spec-ahead-5` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

`CritiqueCitation` (include/midigenesis/orchestration/durable_critique.h) gains `bool located = true`. In
src/orchestration/durable_critique.cpp, the round builder (around line 357: `if (const CriticFinding* f =
findFinding(before, ir.findingId)) rec.citation = citationOf(*f);`) sets `located = false` when the finding is missing
or has bar < 1 or bars < 1; `citationToJson` (line 31) writes `"located": false` and omits `bar`/`bars` only then;
`citationFromJson` (line 45) reads `located` with default true. The citation check (line ~428-455) returns
`orch.critique.citation` "the citation is not located" for an unlocated citation. In
src/orchestration/agent_findings.cpp the critique-round branch (line 393-418) copies `located`; `AgentFinding` gains
`located`; `resolveTarget` is skipped for unlocated findings and the target gets `inSong = false` and a text "not located
in the song" in `NavigationTarget::text()` (line 185). The GUI panel (src/gui/agent_findings_panel.cpp) is a split for
the studio window slot.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core (orchestration, workspace) | **Storage**: workspace
event `critique.round` (schema `mg.critique.round/1`, additive optional field, no schema bump) | **Testing**: CTest,
new `backlog.r8_399.ac01` (tests/core_standalone/mg2672_unlocated_critique_check.cpp, registered in
tests/workspace/CMakeLists.txt beside `core.durable_critique_standalone`) | **Target Platform**: Windows of record, Linux,
macOS | **Project Type**: desktop app + CLI | **Performance Goals**: n/a | **Constraints**: offline, deterministic,
byte-identical located records | **Scale/Scope**: about 1.5 h

## Constitution Check

II offline/deterministic: no provider; PASS. V honest verification: planted fault restores the default bar; PASS. VI no
unsupported claims: removes a false location; PASS. Studio 2.0 durability: append-only records unchanged for located
rounds, old records read by the old route; PASS. Evaluation rules: no metric, score, registry or CHART change; PASS.

## Project Structure

```text
include/midigenesis/orchestration/durable_critique.h    # CritiqueCitation::located
src/orchestration/durable_critique.cpp                   # build, JSON write/read, citation check
include/midigenesis/orchestration/agent_findings.h       # AgentFinding::located
src/orchestration/agent_findings.cpp                     # critique-round branch, target, text
tests/core_standalone/mg2672_unlocated_critique_check.cpp (new)
tests/workspace/CMakeLists.txt                           # backlog.r8_399.ac01
```

**Structure Decision**: an additive optional field under the same schema `mg.critique.round/1`. The reader
(`critiqueRoundFromJson`) does not refuse unknown fields, and a missing `located` defaults to true, so located records
and all stored records keep their bytes; no schema bump is needed.

## Splits (proposed)

GUI confirmation that the studio panel highlights nothing for an unlocated round: split to the studio window slot.
AC-2: no build (covered; limitation recorded).

## Complexity Tracking

None.
