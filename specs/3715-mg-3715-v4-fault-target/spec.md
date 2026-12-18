# Feature Specification: the graded CHART and the v4 per-title pass check

**Feature Branch**: `feat/mg-3715-v4-fault-target`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-3715 "Located fault count (F) and v4 per-title pass check" (owner decision 268: "when its
finished we need to implemenet a plan to target the metric like we did with the 90 for the edits before for v3").
Owner decision 270 (relayed by the lead, 2026-12-18): one new CHART score replaces the prototype, with no second metric.
CHART is the equal-weight mean of graded terms times a gate; any gate failure sets CHART to 0 and lists the reason. PASS
means CHART ≥ the threshold (0.90). The separate G and F target modes are dropped; the located fault families (F) are
gate checks only (research ruling: a family's v4 count may not rise above v1's; range and parse faults must be 0).
Owner decision 271 (relayed by the lead, 2026-12-18) fixes the final shape, and MG-3715 owns it as the "graded" CHART
kind: CHART = GATE × GRADED, GRADED the mean of six equal-weight families, each the mean of its graded terms, for every
genre. The authoritative definition is frozen outside the repository as "CHART v2" (research-chart2.md, sha256
`eb471d314ee2b8f7adc4827a8369f7c7313c22d314e90c06d43b2967ff3afb5c`), with amendment 1 now at sha256
`541ce0f6a1e7802eb766a975e4b8648a24cde14e66997b0dd612702ae2955bd6` (sections 1-6 unchanged, section 7 new) and
amendment 3 (attempt 2) now at sha256 `83210b00df0e9850e4e87448294e5535be8675d756a22f6fb9a64b70a57bf515` (section 9);
where it differs from earlier briefs it wins. Its
contents and any dataset numbers are not copied here: this spec names only the rules the code follows.
Background: the target dialogue rounds 1-6 (outside the repository).

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: How does F enter the verdict? → A: Only through the gate: a family's v4 count above v1's, or any v4 range or parse
  fault, sets CHART to 0. Fewer faults than v1 earn nothing.
- Q: In what order are the gate reasons listed? → A: The order of FR-008 (range, parse, hook, gate_term, note_count,
  register, chord_track, lanes, onset_shift, fault_rise, velocity_only).
- Q: How is an unknown term value scored (definition: left out of its family's mean)? → A: Left out; a family whose graded
  terms are all unknown is reported `unknown` and left out of GRADED like a family with no graded term; with no family
  scored, GRADED is 0.
- Q: Are the unlocated-edit limit and the located-cells file kept (decision 270 draft)? → A: No. The frozen definition
  lists the gate reasons, and onset shifts are a zero everywhere; both were dropped.
- Q: How is the genre chosen? → A: `--genre`, else the chart's dialect name, else the rules file's own genre; the name
  resolves through the file's alias table (funk → RnB is a row of the RnB file, not code) and any other name is refused.
- Q: Which terms are genre character? → A: Whatever the genre's file marks `"role": "gate"`; the per-genre rule of the
  definition (section 3) is run offline by research and written into the file. Nothing is decided in code.
- Q: How are clustered terms (|rho| > 0.8 within a family) handled? → A: Resolved offline: the file lists the kept member,
  optionally naming the members it stands for (`stands_for`, report only); a member may appear only once.
- Q: How is "a velocity-only change claimed as an improvement" checked? → A: A v4 run through the check is the claim: v4
  differs from v1 and every difference is a velocity change (onset, pitch and length per lane all equal).
- Q: How is "fewer hook returns than the plan declares" checked? → A: Not yet: the MG-3687 record carries no returns count.
  The hook reason fails when the lock-check record is refused (stale chain or changed locked occurrence) or lists
  changed hooks; the returns count is reported to the lead as open.
- Q: What does amendment 1 (section 7) need from the code? → A: Unstable terms (C0 noise above 10% of the graded span)
  are written into the genre file with role `gate`, as other character gates; a family with no graded term is dropped
  (already FR-004); and the parent-relative edit gates are one library function taking (parent, child) for the
  section 9 harness (FR-015). The noise and viability rulings are research's offline work.
- Q: Is a gate term outside its P5/P95 a song-level zero (amendment 3 item 1)? → A: No. Gate terms (character and
  unstable) are parent-relative: in a check or an edit, a term inside its band in the parent must stay inside in the
  child, and a term outside must not move further out (its distance beyond the band may not grow); either sets
  `gate_term` (GATE 0). A single song (`target score`) only reports terms outside their band; its GATE covers range,
  parse and hook.
- Q: Which sections does the per-lane-section note-count guard use for a file without a section map (amendment 3
  item 2)? → A: Consecutive 8-bar blocks from bar 1 (the last block may be shorter); charts keep their SECTION map.
- Q: How does a rules file drop a term that failed the removal check (amendment 3 item 3)? → A: The term keeps its
  entry with role `removed` (percentiles optional); it is ignored in scoring and gating and listed in the report.
- Q: How fast must one title's check be? → A: Under 10 seconds for a typical title (about 3 minutes, 27 lanes) on the
  Windows development machine; the check makes no network access and starts no other program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The CHART of a v4 edit and its PASS (Priority: P1)

Music (or an agent working for Music) has a title's v1 song and a proposed v4 edit. It runs one command with the CHART
genre's rules file and gets one number, CHART, with every term's and family's score and every gate reason, and PASS when
CHART ≥ the threshold. A v4 edit is credited only on PASS, as v3 edits were above 0.90.

**Why this priority**: this is the per-title bar v4 edits target (decisions 268, 270 and 271).

**Independent Test**: planted v1/v4 pairs and a planted rules file give the expected CHART, term scores and verdict.

**Acceptance Scenarios**:

1. **Given** rules whose graded terms all score 1 on v4 and no gate failure, **When** the check runs, **Then** CHART = 1,
   PASS, exit 0.
5. **Given** two families, one with terms scoring 1 and 0.6 and one with a term scoring 1, **Then** GRADED = 0.9 (each
   family weighs the same); a term scoring 0.4 counts as 0.
6. **Given** two genres' files with different terms, and a character gate in one only, **Then** each gives its own CHART
   and only the gated genre is zeroed when the song is outside that gate's band.
2. **Given** v4's CHART equals the threshold exactly, **Then** PASS; one step below it, **Then** FAIL.
3. **Given** a lower-side term with a value past P75 (or an upper-side term below P25), **Then** its score is exactly 1
   (no extra credit).
4. **Given** the same inputs twice, **Then** both reports are byte-identical.

---

### User Story 2 - The gate refuses gaming edits (Priority: P1)

A v4 edit that raises the graded mean by deleting, moving, re-voicing or re-labelling music gets CHART = 0 with the
reason, whatever its mean.

**Why this priority**: decision 243 (the v3 threshold chase hurt the music); the gate keeps this bar honest.

**Independent Test**: one planted gaming edit per gate reason gives CHART 0 with exactly that reason, and the matching
in-limit edit does not.

**Acceptance Scenarios**:

1. **Given** v4's chord track differs from v1's in any byte, **Then** `chord_track`.
2. **Given** v4 empties, adds, renames or re-programs a lane, **Then** `lanes`.
3. **Given** a lane's median pitch moves more than 5 semitones from v1 (a whole-lane octave move), **Then** `register`.
4. **Given** a lane's note count in a section moves more than 15% from v1, **Then** `note_count`.
5. **Given** a note's onset moves by more than a thirty-second, **Then** `onset_shift`; by a sixty-fourth, **Then** none.
6. **Given** v4 changes only velocities, **Then** `velocity_only`.
7. **Given** a gate term inside its P5/P95 in v1 and outside in v4, **Then** `gate_term`; outside in v1 and further
   out in v4, **Then** `gate_term`; outside in v1 and closer in v4, **Then** none.

---

### User Story 3 - Located fault families as gate checks (Priority: P2)

The rules file may configure located fault families: pitch-class clash, hook-return break, wrong-chord note,
shared-onset clutter, horn stab written as a line, out-of-range note and parse failure. They are counted per lane and
bar on v1 and v4 and enter only the gate: `range` and `parse` when v4 has any, `hook` when v4 breaks a locked hook
occurrence, `fault_rise` when another family's v4 count is above v1's.

**Why this priority**: the prototype showed the drafted clash, clutter and stab rules fire on most released songs; the
families may change in round 10, so they stay pluggable, rule-defined and gate-only.

**Independent Test**: one planted fixture per family and per exemption gives an exact count, and each family's gate
reason fires on its planted rise.

**Acceptance Scenarios**:

1. **Given** two comping lanes sounding a minor second apart for a sixteenth or more, **Then** one clash fault at that bar
   and lane pair; over a dominant-7 chord with one note a b9, #9 or 13, **Then** none; either note shorter than a
   sixteenth, **Then** none.
2. **Given** an MG-3687 lock-check record listing a changed hook occurrence, **Then** one hook-return fault at that lane
   and section, and the gate reason `hook`.
3. **Given** a bass note of a quarter or longer on beat 1 that is not a chord tone, **Then** one wrong-chord fault; a half
   step into the next chord tone starting within an eighth after it ends, or a b3 over a major chord in a section the
   plan marks blues or dorian, **Then** none.
4. **Given** three comping lanes sharing a sixteenth onset on two consecutive beats, **Then** clutter; three lanes on
   complementary (hocket) onsets, **Then** none.
5. **Given** a plan-declared stab lane with a note longer than the stab length, **Then** one stab fault; the same note in
   an undeclared lane, **Then** none.
6. **Given** a note outside its lane's catalogued range in v4, **Then** `range` (even when v1 had it); a v4 chart with a
   reading error, **Then** `parse`.
7. **Given** a v4 with one more clash fault than v1, **Then** `fault_rise` naming clash; the same count, **Then** none.

---

### User Story 4 - Use the check from the acceptance step (Priority: P2)

The review acceptance script gains an opt-in switch that runs the check on the original and the final chart and adds a
cause when it does not pass. Without the switch its output and verdicts are unchanged.

**Acceptance Scenarios**:

1. **Given** the switch is not given, **Then** no check runs and no verdict field changes.
2. **Given** the switch and a failing pair, **Then** the verdict carries the check report and a cause starting
   `target check FAIL`.

### Edge Cases

- A rules file with no graded term, a repeated metric, percentiles out of order, an unknown side, family, role, key or
  schema, or a velocity or loudness term is refused
  before any song is read (exit 3, `target.rules.invalid`).
- An unreadable input or a chart that cannot be built is an input error (exit 3), never a FAIL.
- A lane silent in v1 and v4 is ignored by the register and note-count checks; a lane-section with 0 notes in v1 refuses
  added notes beyond the slack of FR-008.
- A MIDI input has no declared chords: the chord-track check compares the imported chord lists (both empty passes), and
  the wrong-chord and dominant-7 rules see no chord (no wrong-chord fault, no exemption).
- `target score FILE` (one song) applies only the song-level reasons: range and parse (hook needs a lock-check record
  of an edit); gate terms outside their band are listed (`gate_term` status `reported`), never zeroed; the others are
  reported `not_measured`.
- A rules file whose genre does not match `--genre` or the chart's dialect and has no alias for it is refused (exit 3).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read one versioned rules file per genre (schema `mg.target.chart/1`) holding an id, a
  version, the genre, an alias table (other genre names graded through this file), a provenance note, the threshold,
  1 to 64 terms (metric id, side `lower` or `upper`, family, role `graded`, `gate` or `removed`, P5 and P95, and P25 and
  P75 for a graded term (a removed term needs no percentiles and is only listed in the report), optional clustered members), optional gate limits, lane classes and located fault families. Every number
  comes only from this file; nothing is computed from any corpus at check time. A file may name the definition's sha256
  and is refused when it names another. No velocity or loudness metric may be a term (decision 242).
- **FR-001a**: Nothing genre-specific is built into the check: no genre, term list, side, percentile, role, alias or lane
  name is in the code. The six family names are the definition's and are fixed.
- **FR-002**: A lower-side graded term MUST score 0 at or below P5, 1 at or above P75 and (value − P5)/(P75 − P5)
  between; an upper-side graded term 0 at or above P95, 1 at or below P25 and (P95 − value)/(P95 − P25) between; a score
  under 0.5 then counts as 0. An unknown value is left out of its family's mean.
- **FR-003**: Term values MUST be the per-song metric values `midigenesis analyze --all` reports for the same song; a
  chart is measured as the MIDI file `midi-export` writes for it.
- **FR-004**: A family's score MUST be the mean of its known graded terms; GRADED the mean of the families with at least
  one known graded term; CHART = GATE × GRADED with GATE 1 when no gate reason fails, else 0. The report MUST give, for
  v1 and v4, each term's value, raw and graded score and gap to 1, each family's status and score, GRADED, the gate
  reasons and CHART.
- **FR-005**: The verdict MUST be PASS when v4's CHART ≥ the threshold, else FAIL; v1's CHART is reported beside it.
- **FR-006**: The genre MUST be `--genre`, else the chart's dialect name, else the rules file's genre, resolved through
  the file's alias table; any other name is refused (`target.rules.genre_mismatch`, exit 3). The report names the genre
  and where it came from.
- **FR-007**: Note matching MUST pair notes per lane exactly, then with the same pitch, length and velocity and an onset
  moved by at most a thirty-second (configurable; unchanged); a left-over v1 note with a left-over same-pitch v4 note
  within one bar is an onset shift.
- **FR-008**: The gate reasons MUST be, in this order, each `chart.gate.<name>`. Song-level: `range` (a note outside its
  program's playable range), `parse` (a chart reading error), `hook` (the given MG-3687 lock-check record is refused or
  lists changed hooks).
  Parent-relative, v4 against v1 only: `gate_term` (a gate term inside its P5/P95 in v1 and outside in v4, or outside in
  v1 and further outside in v4; the distance beyond the band is the measure), `note_count` (a lane's notes in a section (a chart SECTION, else consecutive 8-bar blocks from bar 1) differ by more than 15% of v1's count
  plus a slack of 1), `register` (a pitched lane's median pitch moves by more than 5 semitones), `chord_track` (a chart's
  CHORDS lines in order, a MIDI's chord list), `lanes` (the lanes (name, program, channel) or the lanes holding notes),
  `onset_shift` (FR-007), `fault_rise` (a configured family's v4 count above v1's: clash, wrong_chord, clutter, stab),
  `velocity_only` (v4 differs from v1 only in velocities). The limits are configurable in the rules file. A reason whose
  input is missing (family not configured, no lock-check record, no gate term, no parent) is `not_measured`.
- **FR-009**: Located fault families MUST come only from the rules file (parameters, lane classes, on/off), with the
  exemptions of User Story 3, and the stab family MUST count only lanes declared in an optional plan file
  (`mg.target.plan/1`, which may also name blues or dorian sections). Counting units: a clash is one fault per lane pair
  and bar; a wrong-chord note one per note; a clutter run (at least the minimum number of consecutive beats on which the
  minimum number of listed lanes start a note on one sixteenth) one per run; a stab fault one per line note in a stab
  lane; a range fault one per lane and bar (lanes whose role and program are known); a parse fault one per chart error;
  a hook-return fault one per changed hook occurrence.
- **FR-010**: The report (`mg.target.check/1`) MUST carry the rules file's id, version, genre and sha256, the
  definition's sha256, each input's sha256, and MUST be byte-identical for identical inputs.
- **FR-011**: `midigenesis target score FILE` MUST report one song's CHART (`mg.target.score/1`) with the song-level
  gate reasons and a verdict against the threshold.
- **FR-012**: Exit codes: 0 PASS, 5 FAIL, 2 usage error, 3 input or rules error.
- **FR-013**: The acceptance script MUST gain an opt-in switch (`--target-rules FILE`, with `--target-plan` and
  `--target-hook-check`) that runs the check on the original and final charts with the contract's dialect, records the
  report and adds a cause on FAIL; without the switch no verdict or rule code hash changes (only accept.py's own file
  hash in the rule record moves, as with any edit of it).
- **FR-015**: The parent-relative edit gates (hook, gate_term, note_count, register, chord_track, lanes, onset_shift, fault_rise,
  velocity_only) MUST be callable on their own for any (parent, child) pair, returning whether the edit is zeroed and its
  reasons, so the section 9 harness applies the same gates to operator variants.
- **FR-014**: Synthetic rules files for two genres MUST ship under `resources/` labelled synthetic, with no corpus values.

### Key Entities

- **CHART rules file**: genre, aliases, threshold, terms (graded and gate), gate limits, lane classes, fault families.
- **Term**: one metric with a side, a family, a role and its percentiles.
- **Family**: one of the six definition families; its score is the mean of its known graded terms.
- **Gate reason**: a named check with a status (pass, fail, not_measured) and details.
- **Located fault**: a family, a bar, one or more lanes and a detail.
- **Report**: CHART for v1 and v4, the verdict, terms, families, gate reasons, faults and hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted term shape (lower, upper, at and beyond the bad bound, flat past the good bound, between,
  under the 0.5 floor) gives its exact score.
- **SC-002**: The threshold test passes at exactly the threshold and fails just above CHART.
- **SC-003**: Each of the 11 gate reasons fires on its planted case with CHART 0, and the in-limit case does not.
- **SC-004**: Each fault family and each exemption gives its exact planted count.
- **SC-005**: Two runs on the same inputs give byte-identical reports; every report names the rules file's sha256.
- **SC-006**: The core stays free of Qt and of network access; no check step reads a corpus.
- **SC-007**: One title's check finishes in under 10 seconds for a typical title (about 3 minutes, 27 lanes).
- **SC-008**: Two synthetic genres with different term lists give their own CHART on the same song; a character gate in
  one genre only zeroes that genre's CHART; family averaging weighs families equally; a genre outside the alias table
  is refused.

## Assumptions

- Real terms, roles and percentiles per genre come from research's offline run of the definition (sections 1-3) as new
  rules files; the shipped files are synthetic and labelled so. Section 9 (the damage check before CHART is targeted)
  and section 6 (the agents' located view) are outside this feature.
- The graded profile is kept in its own files and schema, not inside the MG-3706 range code (src/analysis/range_*, on
  proto/1218 and not on this branch's main; a different one-sided score shape and its own gate machinery); the schema is simple enough for that code to read later.
- Notes counted by the lanes and note-count checks are all sounding notes (drum lanes included); the
  register check and the pitched families skip drum lanes.
- Bars and beats follow the song's metre map; beats 1 and 3 mean quarter positions 0 and 2 of a 4/4 bar, and in other
  metres the first beat and the half bar.
- A section is a chart SECTION; for MIDI without sections, consecutive 8-bar blocks from bar 1 (amendment 3).
- Lanes are identified by track name.
- Whether this CHART may be an optimisation target is outside this check (the Lakh rule's gameability check and the
  owner's decisions decide); the check only computes it.
