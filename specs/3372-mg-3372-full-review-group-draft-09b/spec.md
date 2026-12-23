# Feature Specification: A re-render that differs from the saved notes is reported and kept apart until accepted

**Feature Branch**: `feat/spec-ahead-9` (spec ahead)
**Feature id**: MG-3372 (Full-review group DRAFT-09b, 4 asks; scheduling group R7-G099, studio CLI)
**Created**: 2026-12-22
**Status**: Draft
**Input**: DRAFT-09b "Re-render drift against the saved version": re-rendering a saved song reports any difference from
the saved notes and keeps them unless the person accepts the new notes.

## What exists on main

- `studio song replay` (MG-2609, src/cli/studio/studio_song_replay.cpp) replays every kept plan of a song's history and
  names the first version, part and event that differ (tests `backlog.mg_2609.ac01_history_replayed`,
  `backlog.mg_2609.ac01_first_difference_named`). It is read only: it never writes notes.
- `studio reproduce` (MG-670, MG-3832) compares one replay with the recorded MIDI. Read only too.
- Missing: the path that writes. MG-3361 adds `studio song create --resume --regenerate`, which compiles the stored
  plan again and commits the new take. After an engine or build change, a regenerate at the same plan and seed would
  replace the saved notes with different ones and nothing would say so. This feature closes that path.

## Clarifications

### Session 2026-12-22

Autonomous run; each answer is the recorded default (reversible lead-level choice, spec ahead).

- Q: Must the build differ for a difference to count as drift? → A: no; any difference at the same plan hash and
  seed is drift; `build_from`/`build_to` appear only when the builds differ (a same-build difference is still
  reported, it means the engine is not repeatable).
- Q: What are the saved notes compared with? → A: the SMF bytes of the compared take's revision; when that revision is
  no longer kept, its recorded `midi_sha256` only, with `first_difference` null and reason "saved notes not kept".
- Q: Does a refused drift write anything? → A: nothing: no revision, no take, no flow-record change; the output is
  the only record, so a rerun gives the same answer.
- Q: How does a refused drift look in JSON and MCP? → A: an error result with code `studio.song.drift` and the
  `drift` record in its details, like other studio refusals.
- Q: Does an accepted drift keep an earlier approval? → A: no; as every regenerate in MG-3361, it clears the
  approval.

## Which source ask each criterion stands for

| AC | Source ask | What it adds | Covered by |
|----|-----------|--------------|------------|
| AC-1 | RR13-0008 (round 7 equivalence e58) | An engine change: "re-render differs" with the first differing event; saved notes kept. | US1 |
| AC-2 | CX015-0553 | The same for a build change; an identical re-render gives no notice. | US1, US2 |
| AC-3 | CX016-0008 | The person may accept the new notes; only then are they saved. | US1 |
| AC-4 | CX016-0274 | The notice names what changed (build) and which saved take it is compared with. | US1 |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A changed re-render keeps the saved notes (Priority: P1)

A person saved a song, then the engine changed. They regenerate at the same plan and seed. The studio reports that the
re-render differs, names the first differing event, and keeps the saved notes. Only when they accept the new notes
are those saved, as a new take.

**Why this priority**: losing approved notes without notice is the risk the review named.

**Independent Test**: an offline flow is generated at seed 1 (take 1); the stored take 1 is then given other MIDI (as
an older build would have made), standing in for an engine change; a regenerate at seed 1 is refused with the drift
notice and the head revision and its MIDI are unchanged; the same command with `--accept-drift` saves take 2.

**Acceptance Scenarios**:

1. **Given** a saved take with plan hash P, seed 1 and MIDI M1, **When** a regenerate at seed 1 makes MIDI M2 ≠ M1,
   **Then** the run commits nothing, prints "re-render differs" with `drift` naming the compared take, the first
   differing track, event index, tick and both events' text, and the build change when the build differs, and exits
   with `studio.song.drift` (exit 7, refused).
2. **Given** that state, **When** the person runs the same command with `--accept-drift`, **Then** take 2 is saved as
   `re_render` with `drift_accepted: true` and the same `drift` record.
3. **Given** a regenerate refused for drift, **When** status is read, **Then** the takes, the head revision and the
   approval are as before the regenerate.
4. **Given** a hand edit committed on the draft branch after take 1, **When** a regenerate runs at any seed, **Then**
   it is refused the same way with reason "edited since take 1" and the edited head kept.

### User Story 2 - An identical re-render says nothing (Priority: P1)

**Independent Test**: generate at seed 1, regenerate at seed 1 on the same build: take 2 is a `replay`, the output has
no `drift` key and no notice.

**Acceptance Scenarios**:

1. **Given** a saved take, **When** a regenerate at the same plan, seed and build gives identical MIDI, **Then** it is
   saved as in MG-3361 with no `drift` key and no "re-render differs" line.
2. **Given** a regenerate at another seed, **When** the MIDI differs, **Then** no drift is reported: a new seed is an
   asked-for change (MG-3361 `re_render`).

### Edge Cases

- Several earlier takes with the same plan and seed: compare with the newest of them.
- The saved MIDI cannot be read or compared: refuse as drift with `first_difference: null` and reason
  "saved notes unreadable" (or "saved notes not kept" when the revision is gone, compared by hash only); never save
  over notes that could not be compared.
- The files differ only in ticks per beat: the first difference names track -1, as `studio song replay` does.
- `--accept-drift` when there is no drift: allowed, no effect (the take is saved as without it).
- `--accept-drift` without `--regenerate`: refused with `studio.usage.regenerate` (exit 2).
- The head was edited by hand after the newest take (the head is not that take's revision): those edited notes are
  saved notes too, so the regenerate is refused the same way with `drift` reason "edited since take N" and
  `first_difference` between the head and the regenerated notes, unless `--accept-drift`; this holds at any seed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Before a regenerate commits, the studio MUST compare its MIDI with the newest earlier take that has the
  same plan hash and seed; when they differ it MUST commit nothing and report `drift`. When the head is not the newest
  take's revision (edited since), it MUST compare with the head instead, at any seed (Edge Cases).
- **FR-002**: `drift` MUST hold `compared_take`, `first_difference` {track, track_name, event, recorded {tick, event},
  replayed {tick, event}}, and `build_from`/`build_to` when the builds differ.
- **FR-003**: A refused drift MUST write nothing and exit 7 (refused) with code `studio.song.drift` (the `drift` record in the
  error details for JSON and MCP), and the text output MUST say "re-render
  differs", the first differing event and "saved notes kept; pass --accept-drift to save the new notes".
- **FR-004**: `--accept-drift` MUST save the take as `re_render` with `drift_accepted: true` and the `drift` record,
  and clear the approval as every regenerate does.
- **FR-005**: An identical re-render, or a re-render at another seed or plan over an unedited head, MUST NOT report
  drift.
- **FR-006**: The first difference MUST be the same one `studio song replay` names for the same two files.
- **FR-007**: The command schemas, the MCP tool and the command catalog golden MUST show `--accept-drift`, `drift`
  and `studio.song.drift`; exported MIDI bytes of flows that never drift MUST NOT change.

### Key Entities

- **Drift record**: the compared take, the first differing event of both sides, the build change.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the engine-change fixture the head revision and MIDI hash are equal before and after the refused
  regenerate, and the notice names the first differing event.
- **SC-002**: The identical fixture gives no `drift` key and no notice.
- **SC-003**: With `--accept-drift`, exactly one take is added, marked `drift_accepted`.
- **SC-004**: Existing studio song and replay tests pass unchanged.

## Assumptions

- Depends on MG-3361 (takes and `--regenerate`); implement on top of it. For a head edited since the newest take this
  feature replaces MG-3361's plain `re_render` with the refusal above.
- No other command writes notes compiled again from a stored plan; `studio song replay`, `studio reproduce` and the
  album export only read.
- The engine change in tests is simulated by a test switch of the host that changes the regenerated notes by one
  velocity step before the comparison (no product host sets it), not by building a second engine; a hand edit of the
  saved take cannot stand in, as it detaches the plan (Edge Cases).
- The studio window's view of drift goes to the studio window slot as a split.
