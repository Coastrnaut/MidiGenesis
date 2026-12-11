# Feature Specification: Context-aware regeneration (RP-216)

**Feature Directory**: `specs/rp-216-context-aware-regeneration`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-216 (P3; bound 2026-12-10 from alloc-research.md, owner 18:05 EST "Draft and bind
tonight"; steer.md 844e3741f §8 "Research order after T6 ($0)" item 7). Design sources:
steer12-6-research-input.md row 18 and §5 step 6 (R-B "once MG-1061/1062 land"; "must not use the 400 USD study's
briefs"); steer12-opp-10-18.md OPP-11 (the baseline is chord-aware, not context-free; section-seam metrics measure the
wrong boundary; region joins need the MG-1061 diagnostics; durations cut at the region end hide the effect);
steer12-research-input.md OPP-11 row (actual-note join metrics plus lock integrity D_lock). Acceptance: "Protocol
committed (sha) before the run; pre-registered comparison on dev fixtures; every pre-registered measure reported; 0 RC1
records used".

## Context

Regenerating a bar range already passes key, chords, meter and the track's register. The contrast to test is the
current chord-aware regeneration (arm A) against chord-aware regeneration plus the declared neighbouring context
(neighbouring notes, motif and other-role onsets; arm B, MG-1061/1062). This feature fixes the protocol now: fixtures,
regions, seeds, arms, outcomes, analysis and failure accounting; it runs offline on dev fixtures only after T6 and after
MG-1061/1062 land.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which fixtures and regions? → A: The 4 album dev fixtures; per fixture 3 regions on the bass track and the same 3
  on one engine-driven harmony track (PAD, KEYS, CHORDS, KEYS for fixtures 01-04): a 4-bar region inside the first
  verse, a 4-bar region ending on the first verse's last bar, and a 2-bar region starting on the second verse's first
  bar: 24 regions. Lead tracks are written themes and stay locked (they carry D_lock).
- Q: Which seeds? → A: 7201, 7202, 7203, 7204, 7205 for both arms (paired): 24 x 5 = 120 pairs.
- Q: Which measures are primary? → A: P1 entry join interval (semitones from the last note before the region to the
  first note inside), P2 exit join interval (last note inside to first note after), P3 join chord-tone share (share of
  the two join notes that are chord tones), and D_lock (locked notes changed; must be 0). Secondary: S1 notes cut at the
  region end, S2 register drift (mean pitch inside minus outside, semitones), S3 the MG-1061 region-join diagnostics as
  landed, reported as named.
- Q: What analysis? → A: Per measure: arm A and B medians, the paired median difference (B - A), counts of pairs where
  B is better, equal and worse by the measure's direction; descriptive only.
- Q: What if MG-1061/1062 change their names or outputs? → A: The protocol records the landed command and field names
  as a binding note before the run; the measures above do not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pre-registered protocol before any run (Priority: P1)

**Why this priority**: the acceptance requires the protocol committed (sha) before the run.

**Independent Test**: The protocol names the dev fixtures (path and blob hash), the regions per fixture, the seeds, the
two arms, every measure with its formula and direction, the analysis (paired, descriptive), the failure classes and an
empty report table with one row per measure.

**Acceptance Scenarios**:

1. **Given** the protocol, **Then** every input is a dev or synthetic fixture; 0 RC1 records, 0 MIDI-lane songs and
   0 briefs of the 400 USD study are used.
2. **Given** the protocol, **Then** the primary measures are region-join measures at the regenerated region's
   boundaries plus lock integrity; section-seam metrics are not primary.
3. **Given** the protocol, **Then** each measure has a planted case showing it can tell a clean join from a broken one.

### User Story 2 - Paired comparison after T6 and MG-1061/1062 (Priority: P2)

**Independent Test**: After the run, every pre-registered measure has a reported paired value (or a stated reason), and
every failed case is counted.

**Acceptance Scenarios**:

1. **Given** the committed protocol, **When** both arms run on each fixture x region x seed, **Then** each measure is
   reported per arm and as a paired difference.
2. **Given** a case that fails in one arm, **Then** it is counted in that arm's failure row and the pair is listed as
   incomplete, not dropped.
3. **Given** any locked note changed in either arm, **Then** D_lock is reported and the case is flagged.

### Edge Cases

- MG-1061/1062 not landed at T6: the run waits; status "blocked (MG-1061/1062)".
- A region at the song start or end (one neighbour only): the missing side's measure is "not applicable", counted.
- Notes cut at the region end by the product: recorded as a known limit; a measure that needs ties across the
  boundary reports the cut count beside it.
- Identical output in both arms: reported as identical, not as a tie in favour of either.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST be one research file under `docs/lab/research-review-audit/after-t6/`, committed by the
  research lead before the run; the report cites its sha.
- **FR-002**: Inputs MUST be dev or synthetic fixtures listed by path and blob hash; 0 RC1 records, 0 MIDI-lane songs, 0
  400 USD study briefs.
- **FR-003**: Arms MUST be A (current chord-aware regeneration) and B (A plus declared context from MG-1061/1062), run on
  the same fixture, region and seed (paired).
- **FR-004**: Measures MUST be listed with formula and direction: primary region-join measures and D_lock; secondary
  measures named; each with a planted clean and broken case.
- **FR-005**: The analysis MUST be descriptive and paired (per-measure paired differences with counts); no p-value and
  no claim family.
- **FR-006**: Every pre-registered measure MUST appear in the report; every failure and incomplete pair is counted.
- **FR-007**: The run is offline, 0 USD, on released or bin-root binaries that contain MG-1061/1062, after T6; no
  build, gate or slot binary.
- **FR-008**: Outcome blind until the run (no run folder, cells file, MidiGenesis-out content, lane-log result field,
  rulings-2026-12-10.md or holdout path read while writing the protocol).
- **FR-009**: No quality claim beyond the measured joins and lock integrity.
- **FR-010**: The design is 24 regions x 5 seeds = 120 pairs (Clarifications); primary measures P1-P3 and D_lock,
  secondary S1-S3.
- **FR-011**: After the fixing commit the fixed part of the protocol MUST NOT be edited; any change is a dated deviation
  note under it (what, why, before or after any run), and the original text stays.

### Key Entities

- **Case**: fixture, region (track, start bar, end bar), seed, arm.
- **Measure**: id, formula, direction, primary or secondary, planted clean and broken case.
- **Paired row**: case key, measure, value A, value B, difference, status.

## Success Criteria *(mandatory)*

- **SC-001**: Protocol commit sha earlier than the first run log line.
- **SC-002**: After the run, 100% of pre-registered measures reported.
- **SC-003**: 0 RC1 records used (input list check against the protocol's fixture list).
- **SC-004**: 100% of failed or incomplete pairs counted.

## Assumptions

- MG-1061/1062 define the declared-context input and region-join diagnostics; the protocol names them by MG id and
  binds to their landed command names before the run (recorded as a protocol note, not a change of measure).
- Times EST.
- The run is done by research or the lead under a later scoped brief that names the runner and the copied binary
  (path and sha256); this feature runs nothing now.
- T6 is research's release of RC1 results (alloc-research.md §0); no run starts before it.
