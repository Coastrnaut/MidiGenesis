# Implementation Plan: MG-453 Region instructions

**Branch**: `453-mg-453-region-instructions` (worktree branch `worktree-agent-aa5f99a4c8f0de530`) | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free region instructions in `mg_core` (`include/midigenesis/orchestration/region_instructions.h`,
`src/orchestration/region_instructions.cpp`): an instruction (text, bars, tracks, chosen notes, constraints, role) is
resolved against a song version into an exact scope (half-open tick range from the song's time map, resolved tracks,
in-scope notes, omitted counts, locked material inside, diagnostics); `instructionPayload` builds the exact minimized
payload (`mg.region.instruction.payload/1`: text, constraints, scope, tempo/metre/key, overlapping chords, in-scope
notes only) and a plain-language scope text; `checkInstructionPatch` reuses MG-362 `checkNotePatch` with
`IngestScope::bars(role, from, to, tracks)` (bars, tracks, footprint, locks) and adds the chosen-note rule. Durable
records (`mg.region.instruction/1` brief blobs + `region.instruction` events, subject = workspace id, naming the
revision and token) are person-only. The undocked `RegionInstructionPanel` edits an instruction, shows the scope and
payload text, and saves.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets for the panel only.

**Primary Dependencies**: MG-362 `checkNotePatch`/`IngestScope`; `TimeMap::barToTick/tickToBar`; MG-320 lock summary
(`orch::lockSummaryOf`, region locks MG-443 via the shared check inside `checkNotePatch`); MG-322 service snapshot;
role profiles (`orch::builtinRoleProfiles()`).

**Storage**: brief blobs + events (no migration).

**Testing**: `core.region_instructions` (Qt-free): resolve oracle on a 3-track, 16-bar fixture with a 3/4 change
(tick ranges, in-scope ids, omitted counts by track, locked note listed, chords overlapping), diagnostics matrix,
payload contains exactly the in-scope ids (JSON scan for every out-of-scope id: absent), patch matrix (inside
accepted; outside bar, other track, unchosen note, locked note, move out, last tick in / first tick out), durable
save/list/reopen, agent and read-only refusals, nothing stored by preview, 100k-note timing. `test_region_instruction_panel`
(offscreen): names, keyboard, scope text, save.

**Performance Goals**: resolve + payload for 100k notes < 200 ms.

**Constraints**: Qt-free, no network; never contacts a provider.

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass. |
| III Data minimization | Pass: payload holds only in-scope material; counts for the rest. |
| IV Locks fail closed | Pass: existing lock invariant in `checkNotePatch`. |
| V Test-first | Pass: red-phase log. |
| VII Provenance | Pass: S811 registered; S560 reused. |
| Studio 2.0 (one lock check, person-only records, no request) | Pass. |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/region_instructions.h, src/orchestration/region_instructions.cpp
src/gui/region_instruction_panel.{h,cpp}
tests/core_standalone/region_instructions_check.cpp, tests/composer_review.cmake, tests/gui/test_region_instruction_panel.cpp
docs/round3/research/mg-453-region-instructions.md, docs/research/*, docs/round3/ux/capability-map.md
```

## Thread and transaction boundaries

Pure resolve/payload/check; one store write per save. UI thread only, bounded work.

## Divergence note

Payload inspection and consent are MG-486/487 (on main); this feature produces the payload and its scope text but does
not route it. MG-456 consumes instructions for inline correction.

## Complexity Tracking

None: the scope check is the MG-362 checker plus one extra rule.
