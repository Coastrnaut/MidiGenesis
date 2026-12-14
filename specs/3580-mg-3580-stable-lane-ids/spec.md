# Feature Specification: Stable lane IDs

**Feature Branch**: `feat/mg-3580-3584-lane-identity`

**Created**: 2026-12-13

**Status**: Draft

**Input**: Lead brief group 1b (32-lane identity), from Codex steer/codex d40c4f92a, "Combined decision for PM and engineering", section "32 is a feature beside A": every lane has a stable ID, separate from its display name; duplicate names are allowed and safe; MCP name matching resolves by stable ID; lock messages carry the ID. Codex: "MCP evaluation takes the first matching name. Require ID selection or reject ambiguity."

## What exists today

Read from the code at integ/build-1000 1ca4de95a.

- Every track of a song already has a number of its own (its stable ID), saved with the song and kept on reopen; an imported legacy file gets missing or repeated numbers filled in (MG-829).
- Locks already follow the stable ID, so two tracks with one name do not freeze each other (MG-829).
- Three MCP tools choose a track by its name alone: `evaluate.metrics` (scope `track`), `score.notes` (`track`) and `evolve.search` (gene `track`). When two tracks share the name, `evaluate.metrics` silently takes the first, `score.notes` silently takes the last, and `evolve.search` the first.
- A lock refusal names a locked track as `track 'Bass' is locked (...)`. With two tracks called Bass, the reader cannot tell which one is meant.

## Clarifications

### Session 2026-12-13

Answered with documented, reversible defaults (build-1000 rules: no blocking questions).

- Q: How does a caller name a track by its stable ID without a schema change? → A: In the same text field, as `id:<n>` (for example `id:31`). The MCP tool catalogue is a shared registry that only the integration lane edits, so the input schemas stay as they are; the lead is told that the field descriptions should mention `id:<n>`.
- Q: What if a track is really called `id:5`? → A: A track whose name is exactly the text given wins; `id:<n>` is read as a stable ID only when no track has that name.
- Q: What happens with a name that two or more tracks share? → A: The tool refuses with a named diagnostic (`mcp.evaluate.ambiguous_track`, `mcp.inspect.ambiguous_track`, `mcp.evolve.ambiguous_track`) whose message lists every matching track as `'<name>' (id <n>)` and asks for `id:<n>`. It never picks one.
- Q: Does every lock message change? → A: No. The ID is added where the name alone does not identify the lane: when another track of the song has the same name, or the name is empty. A refusal about a uniquely named track keeps its MG-3558 wording, so the existing contract and its tests stay valid. Lead decision, reversible.
- Q: Is a track ID 0 or a repeated ID usable? → A: No. `id:<n>` finds only a usable ID (non-zero, held by one track), the rule locks already use.
- Q: `evolve.search` changes a gene's track through the song plan, which knows tracks only by name. What does `id:<n>` do there? → A: It is accepted when it points at a track whose name is unique; the gene then works on that name. When the track's name is shared, the search refuses with `mcp.evolve.ambiguous_track`, since the plan could not tell the tracks apart. A gene naming an unknown track keeps today's behaviour (no guard region for it), so FR-006 holds.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An assistant measures the right one of two same-named lanes (Priority: P1)

A song has two lanes called "Guitar" (a pipeline song with a doubled part). The assistant measures one of them.

**Why this priority**: today the tool measures whichever comes first without saying so; the answer is about the wrong lane.

**Independent Test**: a song with two "Guitar" tracks; call the three tools with the name and with `id:<n>`.

**Acceptance Scenarios**:

1. **Given** two tracks named "Guitar" with IDs 4 and 9, **When** `evaluate.metrics` is asked for track "Guitar", **Then** it refuses with `mcp.evaluate.ambiguous_track` and the message names `'Guitar' (id 4)` and `'Guitar' (id 9)`.
2. **Given** the same song, **When** it is asked for `id:9`, **Then** it measures the second Guitar track and reports that track's name.
3. **Given** the same song, **When** `score.notes` is asked for "Guitar", **Then** it refuses with `mcp.inspect.ambiguous_track`; with `id:4` it lists the first track's notes.
4. **Given** a gene of `evolve.search` naming "Guitar" or `id:9`, **When** the search starts, **Then** it refuses with `mcp.evolve.ambiguous_track` before any candidate is made.
5. **Given** a gene naming `id:<n>` of a uniquely named track, **When** the search starts, **Then** it works on that track as if its name had been given.

### User Story 2 - A unique name works as before (Priority: P1)

**Why this priority**: nearly every song has unique names; nothing may change for them.

**Independent Test**: the same three calls on a song with unique names.

**Acceptance Scenarios**:

1. **Given** a song whose track names are all different, **When** a tool is asked for a name, **Then** the result is the same as before this feature.
2. **Given** an unknown name or an unknown `id:<n>`, **When** a tool is asked for it, **Then** it refuses with the existing unknown-track code.

### User Story 3 - A lock refusal says which lane (Priority: P2)

**Why this priority**: the person must know which of two same-named lanes is locked.

**Independent Test**: two "Bass" tracks, the second locked; change the second.

**Acceptance Scenarios**:

1. **Given** two "Bass" tracks with only the second (id 7) locked, **When** a change touches the second, **Then** the refusal reads `track 'Bass' (id 7) is locked (...)`.
2. **Given** a uniquely named locked track, **When** a change touches it, **Then** the refusal text is unchanged from MG-3558.
3. **Given** a locked note on one of two same-named tracks, **When** it would change, **Then** the refusal names the track with its ID.

### Edge Cases

- A track named exactly `id:3`: the name wins.
- `id:` followed by something that is not a whole number, or a number with a sign or leading zero: treated as a name (and then usually unknown).
- `id:<n>` where two tracks hold ID n (a damaged song): not usable, refused as unknown with a hint that the IDs repeat.
- A track with an empty name: lock messages add its ID.
- 32 tracks with one name each repeated: every message still lists every match; MCP output length limits are the existing ones.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A shared, Qt-free lane lookup MUST resolve a reference text to exactly one track: a track whose name equals the text when only one has it; otherwise, if no track has that name and the text is `id:<n>` with n a usable stable ID, that track.
- **FR-002**: When two or more tracks have the name, the lookup MUST fail with an ambiguity error listing every match as `'<name>' (id <n>)` in stored order, and MUST NOT pick one.
- **FR-003**: When nothing matches, the lookup MUST fail with an unknown error.
- **FR-004**: `evaluate.metrics` (scope track), `score.notes` and `evolve.search` (gene track) MUST use the lookup. Their unknown-track codes stay; their new ambiguity codes are `mcp.evaluate.ambiguous_track`, `mcp.inspect.ambiguous_track` and `mcp.evolve.ambiguous_track`.
- **FR-004a**: In `evolve.search`, `id:<n>` MUST be accepted only for a track with a unique name (the gene then uses that name); a shared name, given by name or by ID, MUST be refused with `mcp.evolve.ambiguous_track` before any candidate is made. An unknown gene track keeps today's behaviour.
- **FR-005**: Lock refusals (`locks.refused`, MG-3558) MUST add ` (id <n>)` after a track's quoted name wherever another track of the song before the change has the same name or the name is empty, for locked tracks and for the track of a locked note.
- **FR-006**: Songs whose track names are unique MUST give the same tool results and the same refusal texts as before.
- **FR-007**: The tool input schemas and the MCP tool catalogue MUST NOT change in this feature; the lead receives the wording change for the field descriptions.

### Key Entities

- **Lane**: one track of a song; its stable ID, its display name (not unique), its role, program, lock flag.
- **Lane reference**: the text a caller gives: a name or `id:<n>`.

## Success Criteria *(mandatory)*

- **SC-001**: For a song with two same-named tracks, 0 of the three tools answer about a track the caller did not single out (each either refuses or answers about the chosen ID).
- **SC-002**: For songs with unique names, the three tools' outputs and the MG-3558 refusal texts are unchanged (the existing tests stay as they are).
- **SC-003**: Every lock refusal about one of several same-named lanes contains that lane's ID.

## Assumptions

- Tests are written and compiled, not run (build-1000 rules); the one full test run comes at 1,000 features.
- MG-3581..3584 build on this lookup; the chart reader (MG-3570, slot-3) can map its 26/27 lanes onto these IDs.
- The GUI already lists tracks with their IDs (track manager) and iterates actual rows; it is not changed here.
