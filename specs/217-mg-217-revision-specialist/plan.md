# Implementation Plan: MG-217 Revision specialist

**Branch**: `worktree-agent-aa2f7586cc1d8077c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/revision_specialist.h` and the Qt-free
`src/orchestration/revision_specialist.cpp`. It reuses:

- the MG-216 `CriticReport` as input (findings, metrics);
- MGL `regenerate_phrase` transactions and `diffProjects` (MG-159);
- `specialist_util` (`dryRun` with the MG-202 lock invariant, plan sections, engines);
- MG-272 `localizeMetric` for re-measurement, the metric registry advisory bands, and MG-274 `objectiveValue` /
  `rankCandidates` for regression checks and variant comparison.

Parts:

- **`proposeRevisions(snapshot, critique, request, ctx)`**: validation; objectives (default bands or caller's);
  finding selection; per finding: skips (track-wide, locked, protected, section boundary, no engine), track choice,
  MGL window, bounded seed attempts, dry run, outside-window check, distinctness, re-measured deviation, regression
  check, change counts; Pareto ranking; ordering; ids.
- **`revisionProposal(snapshot, candidate)`**: MG-202 transaction request authored by `revision_specialist`.
- **`builtinRoleProfiles()`** gains `revision_specialist`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only.

**Storage**: none

**Testing**: QtTest `test_orch_revision`:

- **MGL fixture**: an original inline plan, C major, two 4-bar sections, LEAD (`contour_arch`, REGISTER C5..C6) and
  BASS (`bass_root_fifth`), harmony `C | Am | F | G`; critic threshold 0.05 to obtain bar findings.
- **Independent oracles**: unchanged notes outside the window recounted from note lists; the finding's deviation
  re-localized; change counts from an independent `diffProjects`; pinned-objective metric values recomputed.
- Regression rejection with a pinned objective, locked note and locked track, protected tracks, track-wide findings,
  determinism, bad requests, proposal through the MG-202 state; a standalone step in `orchestration_core_check`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: at most 16 findings x 4 x 8 attempts; defaults 4 x 8 = 32 dry runs

**Constraints**: deterministic; no Qt, no transport, no provider; no plan change

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: typed MGL transactions through MG-202 approval |
| IV MIDI correctness | Pass: compiler-generated material; window-only replacement |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-217/red-phase-build.log` |
| VI Honest quality | Pass: objectives are user constraints; no quality claim |
| VII Provenance | Pass: register entry for MG-217 (no external source needed); MG-274 cites S111 |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/revision_specialist.h  # new
src/orchestration/revision_specialist.cpp                # new
src/orchestration/role.cpp                               # + revision_specialist profile
tests/unit/test_orch_revision.cpp                        # new
tests/core_standalone/orchestration_check.cpp            # + revision step
docs/orchestration/revision-specialist.md                # new
docs/research/round2-musical-intelligence.md             # + MG-217 note
```

## Complexity Tracking

None.
