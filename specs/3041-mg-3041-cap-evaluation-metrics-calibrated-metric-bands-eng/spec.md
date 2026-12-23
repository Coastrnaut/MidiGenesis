# Feature Specification: MG-3041 Every metric shown for each role of a song

**Feature Branch**: `feat/spec-ahead-5`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-3041 (capability evaluation-metrics, calibrated metric bands), AC-1: "each metric reported per role" (CX012-0007); a planted run where it does not hold must be rejected.

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: How is the per-role view asked for? → A: With a new `--by-role` option of `midigenesis analyze`; it adds one `byRole` part to the output and changes nothing else.
- Q: Which metrics does each role list? → A: Every registered metric (the set `--all` lists), with or without `--all`, because the ask is "each metric".
- Q: In what order are roles listed? → A: The score model's role order (drums, bass, piano, lead, pad, strings, arpeggio, guitar, winds, brass, chords, percussion, other); only roles with at least one part appear.
- Q: Do `--melody-track`, `--weights` and `--brief` apply to the per-role songs? → A: No: each role-only song is read with the default rules (its own melody line); those options keep acting on the song-wide output only, and the role entry says so.
- Q: How long may the view take? → A: One full registry pass per role present (at most 13); no limit beyond that, since it is opt-in.

## Background

The full analysis lists every registered metric once, for the whole song. A reader who wants to know how the bass or the drums score on a metric cannot see that: everything is mixed into one number. The calibrated metric bands (style bands built from the project's synthetic reference pieces) are also song-wide.

The ledger text is short. This spec takes its smallest testable reading: an opt-in per-role view in the analysis that, for each role present in the song, lists every registered metric computed on that role's parts alone (as if the song had only those parts, with the song's chords, sections, key and tempo), with each value or its unknown reason. Values only: per-role bands would need new reference statistics and a research ruling, and are not planned here. The song-wide metrics, the CHART, the ranges and every stored score stay exactly as they are.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See each metric for each role (Priority: P1)

A person runs the analysis with the per-role option and sees, for each role (for example bass, drums, lead), the full list of registered metrics with their values for that role's parts alone.

**Why this priority**: it is the whole ask.

**Independent Test**: a planted 8-bar song in C major, 4/4, with chords C-Am-F-G twice and sections A (bars 1-4) and B (bars 5-8), and three parts: drums (kick and snare on the percussion channel, eighth notes), bass (roots and fifths, leaps of a fifth, quarter notes) and lead (stepwise eighth-note line).

**Acceptance Scenarios**:

1. **Given** the planted song, **When** it is analysed with the per-role option, **Then** the output has exactly 3 roles, each listing every registered metric once, in registry order, with the same metric ids as the full listing.
2. **Given** the same song, **When** the per-role value of a metric for the lead is compared with the full-listing value of a song made of the lead part alone, **Then** they are equal.
3. **Given** a metric that needs pitched notes, **When** the drums role is read, **Then** it shows unknown with its reason, never 0.
4. **Given** the same song without the option, **When** it is analysed (with or without the full listing), **Then** the output is byte-identical to today.

---

### Edge Cases

- A role with several parts (two guitars): one entry for the role, computed on all its parts together; the entry names the parts.
- A song with one role: one entry; its role-only song is the song itself, so its values equal the full listing's. A song with no parts: `byRole` is empty.
- Parts with no notes stay in their role and are named; a role whose parts all have no notes is listed with note count 0 and its metrics as the listing gives them for that song (mostly unknown).
- Muted parts: counted in their role as in the song-wide listing (the analysis reads them today).
- A metric that compares parts with each other (arrangement metrics): on one role it reads only that role's parts; the value is shown as computed, with the scope named.
- Songs of every kind the analysis reads (project, MGL or MIDI file) are covered; nothing is written back.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis MUST offer an opt-in `--by-role` option that adds one per-role part; without it the output does not change in any byte.
- **FR-002**: With the option, the output MUST list each role present in the song once, in the score model's role order (drums, bass, piano, lead, pad, strings, arpeggio, guitar, winds, brass, chords, percussion, other), with the names of its parts; roles without parts are left out.
- **FR-003**: For each role, every registered metric MUST be listed once, in registry order, with its value or "unknown" and its reason, computed on a song that keeps only that role's parts and every song-level element (chords, sections, key, tempo and metre), read with the default rules: the song-wide options `--melody-track`, `--weights` and `--brief` do not apply to it.
- **FR-004**: Each per-role entry MUST equal the entry the full listing (`--all`, no other option) gives for a file holding only that role's parts and the song-level elements; this includes the four baseline entries the full listing reads as in the first metric version.
- **FR-005**: Per-role values MUST NOT be fed to the CHART, a range profile, a stored score, a song's revisions or any gate; no metric, metric meaning or registry row changes.
- **FR-006**: The feature's test MUST reject three planted wrong reports, each made from the real report by one edit: one metric removed from the lead entry; one lead value changed so it differs from the role-only song's entry; the unknown flag cleared on one drums entry that is unknown.

### Key Entities

- **Role entry**: role name, part names, note count, metric list (id, value or unknown, reason).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song, 3 of 3 roles each list the full registry, with the same count of metrics as the full listing.
- **SC-002**: For every role and every metric of the planted song, the per-role entry equals the full-listing entry of the role-only song exactly (value, unknown flag, confidence and reason).
- **SC-003**: Each planted wrong report of FR-006 is rejected: 3 of 3.
- **SC-004**: Without the option, the analysis output of the existing analysis tests is byte-identical.

## Assumptions

- "Calibrated metric bands" per role (bands fitted per role from reference pieces) need new reference statistics; whether they are wanted, and from which pieces, is marked "needs research or owner ruling" and is not planned.
- A metric read on one role's parts keeps its definition; the per-role view is a reading of the same metric on a smaller song, named as such, not a new metric.
- The window part (a per-role column in the studio's metric view) is a later split for the studio window slot.

## Notes

- Size: about 2 hours. No split beyond the window part (MG-3041-gui).
- Ruling needed: per-role calibrated bands (Assumptions).
