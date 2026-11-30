# Implementation Plan: MG-216 Independent critic

**Branch**: `worktree-agent-aa2f7586cc1d8077c` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds `include/midigenesis/orchestration/independent_critic.h` and the Qt-free
`src/orchestration/independent_critic.cpp`. It reuses:

- `analysis::localizeMetric` (MG-272) and the metric registry for every measurement;
- `evo::defaultOfflineCriticMetrics`, `evo::Critique` and its strict parser (MG-281) for the default metric set and the
  interoperable output;
- `specialist_util` (`providerCommentary`, `sectionAtBar`).

Parts:

- **`CriticInput` / `criticInputFrom(snapshot)`**: the critic's whole input (score, intent constraints, explicit
  context). No snapshot, plan, history, pending change or rationale is passed to `critique`.
- **`critique(input, options, ctx)`**: option checks, per-metric localization, findings (value, typical, deviation,
  severity, confidence, notes, lock flag, role, text, suggestion), unknowns, ordering and bound, basis and summary,
  optional commentary rejected on listening claims.
- **`claimsListening(text)`**, **`criticReportToJson`**, **`toCritique`**.
- **`builtinRoleProfiles()`** gains `independent_critic` (proposes no change).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (metric registry, localization, MG-281 critique schema, MG-202 snapshot types,
MG-203 role contract).

**Storage**: none

**Testing**: QtTest `test_orch_critic`:

- **Hand-built score**: eight bars of stepwise eighth notes with a leaping fifth bar (PPQ 96, 4/4). Eighth notes
  (8 per bar) because MG-272 bar slices with only four notes have an unknown stepwise value (convergence T013).
- **MGL fixture**: an original inline plan, C major, two 4-bar sections, LEAD (`contour_arch`) and BASS
  (`bass_root_fifth`), harmony `C | Am | F | G`.
- **Independent oracle**: recounts the stepwise share of bars directly from the notes.
- Independence (approved change with a marker rationale vs fresh snapshot), explicit context, unknowns, bad options,
  locks, schema round trip, scripted mock provider, a standalone step in `orchestration_core_check`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: one localization per metric (6 by default)

**Constraints**: deterministic; no Qt, no transport, no audio; no new measure

**Scale/Scope**: 1 header, 1 source, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines, safe integrations | Pass: read-only; no change proposed |
| IV MIDI correctness | Pass: read-only |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-216/red-phase-build.log` |
| VI Honest quality | Pass: symbolic basis stated; unknowns reported; listening claims rejected |
| VII Provenance | Pass: metric families' register sources as mapped for MG-216 |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/independent_critic.h  # new
src/orchestration/independent_critic.cpp                # new
src/orchestration/role.cpp                              # + independent_critic profile
tests/unit/test_orch_critic.cpp                         # new
tests/core_standalone/orchestration_check.cpp           # + critic step
docs/orchestration/independent-critic.md                # new
docs/research/round2-musical-intelligence.md            # + MG-216 note
```

## Complexity Tracking

None.
