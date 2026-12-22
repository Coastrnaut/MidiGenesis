# Feature Specification: MG-2830 P001 D-minor F# share with its denominator and instruments (additions to MG-1108)

**Feature Branch**: `feat/r7-g046-mgl` (spec directory `2830-mg-2830-additions-mg-1108-pcps`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2830: Rule-8 addition to the passed MG-1108: P001 with seed 2026, realised in D minor through studio lab arm A1 and A2: the F# share stays under 1% of the duration. AC-1: D-minor ambience checks exist, but the exact P001 instrument and the share's denominator need a joined fixture. The opt-in key report gains a denominator block and a per-track breakdown; a committed joined fixture records each pitched track of P001 seed 2026 for A1 and A2; a new test checks report, fixture, sums and the F# bound. No generator change. Offline."

## Clarifications

### Session 2026-12-21

Autonomous run: answers are documented reversible defaults chosen under the owner's standing instruction, not owner approvals.

- Q: What happens if one pitched instrument of P001 is at or above a 0.01 F# share while the song as a whole is below it? → A: The fixture records the true value; the per-track bound stays a requirement, and a failing instrument is reported to the lead and research as a finding instead of being hidden by a generator change in this feature (FR-005).
- Q: Which program number is reported for a track that never set one? → A: The track's stored General MIDI program as the song holds it (0 when unset), the same value the MIDI export writes (FR-002).
- Q: Is the new block also written by `--replay` runs? → A: No; `--replay` keeps ignoring `--key-report` as today, so replay output is unchanged (FR-006).
- Q: Which tracks count as excluded? → A: Exactly the tracks the histogram already skips: role drums or role percussion (FR-001).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The F# share says what it is a share of (Priority: P1)

A researcher reading `studio lab arm --key-report` for P001 sees the F# share (pitch class 6) of a D-minor song. Today the report gives twelve shares but not what they are divided by, nor which instrument plays the out-of-key notes. With this feature the report names its denominator (total note duration in ticks of the pitched tracks, with the excluded drum and percussion tracks named) and lists each pitched track with its name, role, General MIDI program, duration and ticks per pitch class.

**Why this priority**: The full review (RR22-0001) found that the D-minor check exists but that its denominator and the instrument behind it were never pinned, so a change in what is counted could pass unnoticed.

**Independent Test**: `cli.mg2830_p001_fsharp_joined` runs P001 seed 2026 on arms A1 and A2 with `--key-report`.

**Acceptance Scenarios**:

1. **Given** P001 with seed 2026, **When** `studio lab arm --arm A1 ... --key-report --json` runs, **Then** `result.key_report.denominator` gives the basis text, the total ticks and the excluded tracks, and `result.key_report.tracks` lists every pitched track with name, role, program, ticks and twelve pitch-class tick counts.
2. **Given** the same report, **When** the per-track ticks are added up, **Then** they equal the denominator's total, and each `pc_histogram` share equals the summed pitch-class ticks over the total, rounded to 6 decimals.
3. **Given** the same run without `--key-report`, **When** it runs, **Then** the output and the MIDI hash are unchanged (no key report at all).

---

### User Story 2 - A joined fixture pins the instruments and the bound (Priority: P1)

A reviewer wants the exact P001 instruments and F# durations recorded, so that a later change in orchestration or counting shows up as a fixture difference, and the "under 1%" claim is checked for the song and for every pitched instrument.

**Why this priority**: AC-1 asks for the joined fixture.

**Independent Test**: the same test compares the report with the committed fixture.

**Acceptance Scenarios**:

1. **Given** the committed fixture for P001 seed 2026, **When** the test runs A1 and A2, **Then** each arm's pitched tracks (name, role, program, ticks, F# ticks) and total ticks equal the fixture exactly.
2. **Given** each arm, **When** the F# share is computed overall and per pitched track, **Then** each is below 0.01.
3. **Given** a planted fault (the denominator counting drum notes, or a track left out of the breakdown), **When** the test runs, **Then** it fails.

### Edge Cases

- A song with no pitched notes: denominator total 0, shares 0, empty track list (existing behaviour of the histogram kept).
- A track with zero notes: listed with 0 ticks (it is pitched), so the list names every pitched track.
- The fixture's prompt text is read from tuning.json by id P001, not copied, so the prompt has one home.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The key report MUST carry a `denominator` object: `basis` (a fixed sentence naming note-duration ticks of pitched tracks, drums and percussion excluded), `total_ticks` (integer) and `excluded_tracks` (names of the tracks with role drums or percussion, in song order; the same tracks the histogram already skips).
- **FR-002**: The key report MUST carry `tracks`: one entry per pitched track in song order with `name`, `role`, `program` (the track's stored General MIDI program, 0 when unset), `ticks` (integer) and `pc_ticks` (12 integers, pitch class 0 = C).
- **FR-003**: Sum over tracks of `ticks` MUST equal `total_ticks`, and `pc_histogram[i]` MUST equal sum of `pc_ticks[i]` over `total_ticks`, rounded to 6 decimals (the existing rounding).
- **FR-004**: A committed joined fixture MUST record, for P001 seed 2026 and arms A1 and A2, `total_ticks` and each pitched track's name, role, program, ticks and F# ticks; the test compares exactly.
- **FR-005**: For P001 seed 2026 on A1 and A2 the F# share MUST be below 0.01 overall and on every pitched track that has at least one note.
- **FR-006**: The existing key report fields (declared, stored, notes_only, pc_histogram, mode_agrees, tonic_agrees) MUST keep their values; the lab arm output without `--key-report`, the songs and their MIDI hashes MUST stay byte-identical; no generator, golden or stored song changes.
- **FR-007**: Offline and deterministic; no provider.

### Key Entities

- **Denominator**: what the pitch-class shares are divided by (basis, total ticks, excluded tracks).
- **Track breakdown**: one pitched track's identity (name, role, program) and its duration per pitch class.
- **Joined fixture**: the P001 id, seed, arms and their expected track breakdowns, joined to the prompt text in tuning.json by id.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 2 of 2 arms match the fixture exactly (total and every pitched track).
- **SC-002**: F# share below 0.01 on 2 of 2 arms overall and on every pitched track with notes.
- **SC-003**: The sum identity (FR-003) holds on 2 of 2 arms for all 12 pitch classes.
- **SC-004**: 2 planted faults (drums counted, a track dropped) are caught.
- **SC-005**: The existing tests cli.r6_lab_arm_minor_mode and cli.r6_lab_arm_key_report still pass unchanged.

## Assumptions

- "Duration" means note-duration ticks (the MG-889 histogram basis), not seconds; ticks are tempo-independent and are what the existing share uses.
- The predecessor MG-1108 passed; its spec folder is not edited.
- No listening or musical quality claim.
