# Research: MG-191 Arrangement tools

## D1 Expected registers from the orchestration lanes
- **Decision**: a part's expected register is the `gen::defaultLanes()` entry of its role (low, high, density budget per beat);
  drums and percussion have none.
- **Rationale**: the same lanes drive the library's orchestration pass, so the report and the preview agree.
- **Alternatives**: register from the plan's `REGISTER` (not always present; reported separately as the part's actual range).

## D2 Orchestration preview on unlocked parts only
- **Decision**: copy the score's unlocked parts, run `gen::orchestrate(copy, lanes, timeMap)`, diff per part (pitches moved =
  notes with equal id and different pitch; thinned = before − after); clashes via `gen::findClashes` over all parts (locked parts
  unchanged) before and after.
- **Rationale**: the library pass honours note locks but not track locks; excluding locked parts makes the preview lock-safe.

## D3 Density
- **Decision**: onsets per part per score section; notes per beat = onsets / (sum of meter numerators over the section's bars);
  `active_roles` unique role names of parts with onsets, in role enum order.

## D4 Section plans
- **Decision**: `arrangement.templates` pages over the catalog (id, name, family, meter, tempo, sections, total bars, minutes,
  aliases). `arrangement.sections` takes exactly one of `template` (id or alias, `gen.unknown_form`) or `spec`
  ("label:bars:energy:ROLES,...", `gen.bad_template`), optional `tempo`; returns sections with 1-based start/end bars (inclusive),
  energy, role names (empty list = all roles), totals.

## D5 Transitions
- **Decision**: `gen::generateTransition` with the MG-187 context, `boundary_bar` (1-based bar the next section starts on, default
  start_bar + bars), `window_beats` 1..16, `kind` fill|pickup|riser|bridge, optional `next_key`; result reports `window`
  {start_tick, end_tick}; events outside the window are dropped and counted (defensive), velocities clamped 1..127.

## D6 Change scope
- **Decision**: one `adjust_track` per change entry in one transaction; after `createCandidate`, compare base and candidate: every
  unnamed part's `Track` value identical, `sections`, `chords`, time map meters identical. Changed scope = named parts whose value
  differs. Violation discards the candidate (`mcp.arrangement.scope`).
- **Rationale**: "change scope" acceptance made checkable from the stored candidate, independent of the engine's diff.
