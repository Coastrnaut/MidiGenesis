# Implementation Plan: MG-472 Agent findings view

**Branch**: `472-mg-472-agent-findings-view` (worktree branch `worktree-agent-aa230ad7124b2003a`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/472-mg-472-agent-findings-view/spec.md`

## Summary

Qt-free findings record and read model in `mg_core` (`include/midigenesis/orchestration/agent_findings.h`,
`src/orchestration/agent_findings.cpp`) plus an undocked Qt `AgentFindingsPanel`.

- `recordCriticFindings(song, ids, task, report, at)` stores an MG-216 `CriticReport` of a durable task as one blob
  (kind diagnostic, schema `mg.critic.findings/1`: every finding's metric, kind, bar, bars, track, value, typical,
  deviation, severity, confidence, note ids, locked, suggested role, text, suggestion; the report's metrics, unknowns
  and basis) and one append-only `critic.findings` event (subject = task, payload {schema, record, findings}). Idempotent
  by blob hash; an empty report stores nothing; read-only, unknown task and malformed findings refused.
- `buildFindingsView(song, sessions, session)` loads the MG-359 session, then for every task reads `eventsFor(task)`:
  `critic.findings` (blob, verified), `candidate.rationale` (MG-455 blob) and `critique.round` (MG-374 citation). Each
  finding becomes an `AgentFinding` with source, task key, role, recorded severity (or none), level, measured values,
  explanation, location, caveats and a `NavigationTarget` resolved on the head snapshot of the session's branch
  (`TimeMap::barToTick`, sections overlapping the bars, cited note ids split into present/missing). Damaged records
  become notes. Sorted by FR-007. Reads only.
- `metricCaveats(metric)` returns the MG-257 registry caveats (direction, kind, advisory range, unknown conditions) and
  the measurement basis (`kMeasurementBasis` of MG-374); unregistered metrics say no caveats are available.
- `AgentFindingsPanel` (src/gui): a table (Severity, Role, Where, Explanation, Source), a caveat area for the current
  row, the full text and a status line; Enter and double-click emit `navigateRequested(track, fromTick, toTick, notes)`
  and store the last target; severity is a word column (non-colour cue).

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel.

**Primary Dependencies**: MG-216 `CriticReport`/`CriticFinding`; MG-374 `critiqueRoundFromJson`, `kMeasurementBasis`;
MG-455 rationale record format (`kCandidateRationaleEvent`, blob kind candidate); MG-359 `SessionService::load`;
MG-257 `findMetricSpec`; MG-218 role profiles; workspace service snapshots.

**Storage**: one blob + one event per recorded report; no migration, no new table.

**Testing**: `core.agent_findings` (Qt-free, mode fixture: 20-bar Bass song, sections intro 1-4 / verse 5-12 / chorus
13-20): record a two-finding critic report (severity 0.8 and 0.2, note ids of bar 6 and one id that does not exist),
a rationale with one finding at bar 14, a critique round event built with `critiqueRoundToJson`; oracle on every
field, order, levels, targets (ticks 9600..11520 for bar 6, section "verse"), caveats from the registry, stated caveat,
idempotency, empty report, read-only and unknown-task refusal, damaged blob note, viewing stores nothing, no listening
or reasoning claims; timing smoke 64 tasks x 64 findings < 2 s (Release only; logged). `test_agent_findings_panel`
(offscreen): spoken names, rows, severity words, Enter and double-click emit the target, caveat area follows the row.

**Constraints**: Qt-free core, no network, no transcripts, viewing stores nothing.

**Scale/Scope**: <= 64 findings per report (MG-216 limit); NFR-003 4096 findings per session.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free, deterministic core | Pass: core code links mg_core only; same records give the same view. |
| III Optional integrations | Pass: no provider, no network. |
| V Test-first | Pass: red-phase log before implementation. |
| VI Honest measurable quality | Pass: severity only as recorded; caveats state measurements are not quality; no listening claims. |
| VII Provenance | Pass: S850, S851 registered. |
| Studio 2.0 (durable records only; no private reasoning) | Pass: stated findings labelled as the result's statement. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/agent_findings.h, src/orchestration/agent_findings.cpp
src/gui/agent_findings_panel.{h,cpp}
tests/core_standalone/agent_findings_check.cpp, tests/agent_insight.cmake (new include), tests/gui/test_agent_findings_panel.cpp
docs/round3/research/mg-472-agent-findings-view.md, docs/research/sources.json, docs/research/source-register.md,
docs/round3/research/research-review.md, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Recording: one store transaction (idempotency check inside it). Viewing: one session load plus one reader snapshot for
events and blobs, one head snapshot for the target; UI thread only calls the read model (bounded, no provider work).

## Divergence note

MG-467..471 (role catalog, task cards, progress map, timeline task events, provenance badges) are built in parallel by
another agent. This feature uses separate files (`agent_findings.*`, `tests/agent_insight.cmake`). A shared view model
of task state may emerge (role, task key, region, provider label); the lead may later fold it into the MG-468 cards.
Specialist role findings (bass, harmony, ...) are not persisted today; only the three durable sources are shown.

## Complexity Tracking

None.
