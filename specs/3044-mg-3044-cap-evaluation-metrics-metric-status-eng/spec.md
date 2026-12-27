# Feature Specification: MG-3044 Lead-line lookup states in the metrics batch: missing, no match and invalid apart

**Feature Branch**: `feat/spec-ahead-5` (spec folder `specs/3044-mg-3044-cap-evaluation-metrics-metric-status-eng`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-3044, capability evaluation-metrics, metric.status. AC-1: no-match, missing and invalid are shown as separate states; a planted run where they are merged must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: When is a name "no match" rather than "invalid"? → A: No match when no track of the song has exactly that name (a `#N` value is never no match); invalid when one or more tracks have it but the pick fails (two tracks share it, or the one track is empty, drums or percussion), and for every `#N` that fails (past the last track, empty, drums or percussion).
- Q: Where do the counts go in the summary? → A: One object `lead_states` with `mapped`, `missing`, `no_match`, `invalid` and `not_looked_up`, present only when a lead map was given.
- Q: Does a song in the "missing" state change its row? → A: No; it is scored with the default melody line as today and its lead column stays empty; only the summary count shows it.
- Q: Does the reason text after the state change? → A: No; the existing reason follows the state word unchanged, so "error: melody-track: " stays the prefix.
- Q: Does the result schema in the studio command catalogue change? → A: Yes, `lead_states` is added there as an optional object, so the catalogue's check of the summary still passes.

### Session 2026-12-25

Checklist repair (requirements review of 2026-12-25, gate 6): FR-001 said every listed song gets one of four states, while
the edge case and FR-003 count unreadable songs as `not_looked_up`. The answers write down what is built at c4f3744e99; each
is a reversible lead decision (no one asked).

- Q: Which state does a listed song get when it cannot be read or parsed? → A: `not_looked_up`, a fifth state outside the
  four lookup states, whether or not the map has a line for it; it keeps its io or parse error. Every song that can be read
  gets exactly one of the four lookup states, so the five counts add up to the row count.
- Q: What is a "sounding pitched track"? → A: A track that has at least one note and is neither a drum nor a percussion
  track.

## Background

The ledger text is short. This spec takes its smallest testable reading. The all-metrics batch table (MG-3703) scores a list of songs and can take a lead map that names each song's lead line (a track name, or `#N` for the N-th track). Today three different situations are hard to tell apart: a song with no line in the lead map is scored with the default melody line and nothing says so; a name that matches no track of the song and a name or number that points at an empty, drum, ambiguous or out-of-range track give the same message. This feature gives every listed song one lead-lookup state, shows the state in the failed rows' status, and counts the states in the run summary. Metric values, the table's columns and every scored row stay byte-identical; the range profiles that read the table read only scored rows.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each song's lead lookup has one named state (Priority: P1)

A person runs the batch over five songs with a lead map and sees, in the summary, how many songs were mapped, missing, no match and invalid, and in each failed row which of the two failure states it was.

**Why this priority**: it is the whole ask.

**Independent Test**: a list of five made-up songs and a lead map: song A maps to its pitched track "Lead"; song B has no map line; song C maps to "Vocal", a name it does not have; song D maps to "Drums", its drum track; song E maps to `#9` and has 3 tracks.

**Acceptance Scenarios**:

1. **Given** that run, **When** the summary is read, **Then** it counts mapped 1, missing 1, no_match 1, invalid 2.
2. **Given** that run, **When** the table is read, **Then** A and B are scored rows exactly as today (B with an empty lead column), C's row status names "no_match" and D's and E's name "invalid", each after the existing "error: melody-track: " prefix, with the reason.
3. **Given** a name that two tracks of a song share, **When** that song is scored, **Then** its state is "invalid" (the reason says the name is ambiguous).
4. **Given** a run without a lead map, **When** the summary is read, **Then** it has no lead-state counts and is byte-identical to today.

---

### Edge Cases

- A map line naming a song the list does not have, or a duplicate line, is still refused before scoring, as today.
- A song that cannot be read or parsed keeps its io or parse error; its lead state is not counted (it never reached the lookup), and the summary says how many were not looked up.
- The drum-part mode refuses a lead map today and keeps doing so.
- Songs of every kind the batch reads (project, song text, MusicXML or MIDI file) are covered; nothing is written back to them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: With a lead map, every listed song that can be read and parsed MUST get exactly one lead-lookup state, and a song that cannot is `not_looked_up` (see Edge Cases): "mapped" (the line names one sounding pitched track, that is a track with at least one note that is neither drums nor percussion), "missing" (the song has no map line), "no_match" (no track of the song has exactly that name; a `#N` value is never no_match) or "invalid" (a name that two or more tracks share, or that names an empty, drums or percussion track; a `#N` past the last track or naming such a track).
- **FR-002**: A failed row MUST show its state in its status as "error: melody-track: no_match: <reason>" or "error: melody-track: invalid: <reason>", with today's reason text unchanged; scored rows (mapped and missing) do not change in any byte.
- **FR-003**: With a lead map, the run summary MUST carry `lead_states` with the counts `mapped`, `missing`, `no_match`, `invalid` and `not_looked_up` (read or parse errors), which add up to the row count; without a lead map the summary does not change. The command catalogue's result schema lists `lead_states` as optional.
- **FR-004**: Metric values, the table's columns and their order MUST not change.
- **FR-005**: The feature's test MUST reject two planted wrong reports: C's state shown as "invalid" (no match merged into invalid), and the summary with B counted as mapped (missing merged into mapped).

### Key Entities

- **Lead-lookup state**: one of mapped, missing, no_match, invalid, per listed song that can be read; a song that cannot be read or parsed is not looked up.
- **Lead-state counts**: the four counts plus not looked up, in the summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the five-song run, 5 of 5 songs get the expected state and the counts are 1, 1, 1, 2.
- **SC-002**: Both planted wrong reports of FR-005 are rejected: 2 of 2.
- **SC-003**: The table of the existing batch tests is byte-identical in every scored row, and their summaries without a lead map are byte-identical.

## Assumptions

- "metric.status" is read as the status of the lead lookup that decides which notes the melody metrics read; the per-metric status cells ("known" or the unknown reason) are not changed.
- `midigenesis analyze --melody-track` keeps its own message; a matching change there is out of scope.
- No metric, metric meaning or registry row changes; no CHART reading changes.
