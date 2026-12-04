# Data model (MG-665)

## OverflowLane (decompile result)
| Field | Type | Rule |
|-------|------|------|
| name | string | valid unique MGL identifier, base `<plan track name>_overlap`, allocator suffix `_2`, `_3`, ... on collision |
| track | index | score track index of the original track (0-based), into `DecompileResult::trackNames` |

Order: by original track index, then lane creation order. A track has 0..k lanes; k = (max same-pitch overlap depth) - 1.

## Lane track (plan)
- TRACK with role, channel, program copied from its original track; no ENGINE; one PATCH bars 1..total with `note` ops.
- Invariant: no two notes of the same pitch overlap within the lane.

## Note event (comparison)
(start tick, duration ticks, pitch, velocity, articulation); multiset per original track including its lanes.

## Diagnostic `mgl.decompile.overlap`
severity note; message `<n> same-pitch overlapping note(s) were moved to overflow lane track(s) <lane>, ...`; path =
first moved note `/tracks/<i>/notes/<k>`.
