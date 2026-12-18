# Feature Specification: v4 per-title pass check (one CHART: graded terms × gate)

**Feature Branch**: `feat/mg-3715-v4-fault-target`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-3715 "Located fault count (F) and v4 per-title pass check" (owner decision 268: "when its
finished we need to implemenet a plan to target the metric like we did with the 90 for the edits before for v3").
Owner decision 270 (relayed by the lead, 2026-12-18): one new CHART score replaces the prototype, with no second metric.
CHART is the equal-weight mean of graded terms times a gate; any gate failure sets CHART to 0 and lists the reason. PASS
means CHART ≥ the threshold (0.90). The separate G and F target modes are dropped; the located fault families (F) are
gate checks only (research ruling: a family's v4 count may not rise above v1's; range and parse faults must be 0).
Background: the target dialogue rounds 1-6 (outside the repository).

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: Which cells count as located when no located-fault families are configured and no located-cells file is given?
  → A: None; every edit is unlocated, so the unlocated-edit limit and the onset-shift check apply to the whole song.
- Q: In what order are the gate reasons listed? → A: The order of FR-008 (range, parse, hook, chord_track, lanes,
  register, note_count, onset_shift, unlocated_edits, fault_rise, range_term).
- Q: How is an unknown term value scored? → A: 0, and the term is listed as unknown; it lowers the mean and is never a
  gate failure by itself.
- Q: How does F enter the verdict? → A: Only through the gate: a family's v4 count above v1's, or any v4 range or parse
  fault, sets CHART to 0. Fewer faults than v1 earn nothing.
- Q: Is the unlocated-edit limit (5% of notes) kept although decision 270's list does not name it? → A: Yes, as a gate
  reason from the original MG-3715 brief ("located edits only"); a rules file may relax it (share 1 turns it off). Reported
  to the lead for confirmation.
- Q: Is the external CHART floor (v4 not below v1's CHART) kept? → A: No; the CHART is now this score, and PASS is the
  threshold. The old range terms survive only as the range_term gate (P5/P95).
- Q: How is the genre chosen (owner, relayed by the lead: every genre, not just funk)? → A: One rules file per genre with
  its genre, terms and genre-character exclusions; `--genre` must match the file; nothing genre-specific in code.
- Q: How fast must one title's check be? → A: Under 10 seconds for a typical title (about 3 minutes, 27 lanes) on the
  Windows development machine; the check makes no network access and starts no other program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The CHART of a v4 edit and its PASS (Priority: P1)

Music (or an agent working for Music) has a title's v1 song and a proposed v4 edit. It runs one command with the CHART
rules file and gets one number, CHART, with every term's score and gap to 1 and every gate reason, and PASS when CHART
≥ the threshold. A v4 edit is credited only on PASS, as v3 edits were above 0.90.

**Why this priority**: this is the per-title bar v4 edits target (decisions 268 and 270).

**Independent Test**: planted v1/v4 pairs and a planted rules file give the expected CHART, term scores and verdict.

**Acceptance Scenarios**:

1. **Given** rules whose terms all score 1 on v4 and no gate failure, **When** the check runs, **Then** CHART = 1, PASS,
   exit 0.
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
5. **Given** a note's onset moves by more than a thirty-second outside the located bars, **Then** `onset_shift`.
6. **Given** more than 5% of v1's notes change outside the located cells, **Then** `unlocated_edits`.
7. **Given** an old range term's value outside its P5/P95 on its bad side, **Then** `range_term`.

---

### User Story 3 - Located fault families as gate checks (Priority: P2)

The rules file may configure located fault families: pitch-class clash, hook-return break, wrong-chord note,
shared-onset clutter, horn stab written as a line, out-of-range note and parse failure. They are counted per lane and
bar on v1 and v4 and enter only the gate: `range` and `parse` when v4 has any, `hook` when v4 breaks a locked hook
occurrence, `fault_rise` when another family's v4 count is above v1's. v1's located faults mark the cells where edits
are located.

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

- A rules file with no terms, a repeated metric, percentiles out of order, an unknown side, key or schema is refused
  before any song is read (exit 3, `target.rules.invalid`).
- An unreadable input or a chart that cannot be built is an input error (exit 3), never a FAIL.
- A lane silent in v1 and v4 is ignored by the register and note-count checks; a lane-section with 0 notes in v1 refuses
  added notes beyond the slack of FR-008.
- A MIDI input has no declared chords: the chord-track check compares the imported chord lists (both empty passes), and
  the wrong-chord and dominant-7 rules see no chord (no wrong-chord fault, no exemption).
- `target score FILE` (one song) applies only the gate reasons that need no v1: range, parse and range_term; the others
  are reported `not_measured`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read one versioned rules file (schema `mg.target.chart/1`), one per genre, holding an id,
  a version, the genre it is for, a provenance note, the genre-character exclusions (metric and reason: metrics the file
  says must not be graded for this genre, refused as terms and listed in the report), the threshold, 1 to 16 graded terms (metric id, side `lower` or `upper`, P5, P25, P75, P95), optional
  old range terms (metric, side, P5, P95), optional gate limits and optional located fault families. Every percentile,
  threshold and limit comes only from this file; nothing is computed from any corpus at check time.
- **FR-001a**: Nothing genre-specific is built into the check: no genre, term list, side, percentile, exclusion or lane
  name is in the code. The genre is named by the rules file; `--genre G` on the command line, when given, must equal the
  file's genre (else `target.rules.genre_mismatch`, exit 3). Chart headers carry no genre (the dialect only selects how the
  chart is read), so the file or the command line names it.
- **FR-002**: A lower-side term MUST score 0 at or below P5, 1 at or above P75 and (value − P5)/(P75 − P5) between; an
  upper-side term MUST score 0 at or above P95, 1 at or below P25 and (P95 − value)/(P95 − P25) between. An unknown value
  scores 0 and is listed.
- **FR-003**: Term values MUST be the per-song metric values `midigenesis analyze --all` reports for the same song; a
  chart is measured as the MIDI file `midi-export` writes for it.
- **FR-004**: CHART MUST be the mean of the graded term scores times the gate (1 when no gate reason, else 0). The report
  MUST give, for v1 and v4, each term's value, score and gap to 1, the mean, the gate reasons and CHART.
- **FR-005**: The verdict MUST be PASS when v4's CHART ≥ the threshold, else FAIL; v1's CHART is reported beside it.
- **FR-006**: Located cells MUST be the union of the (lane, bar) cells of v1's located faults and of an optional
  located-cells file (`mg.target.located/1`: lane name, first and last bar from 1). With neither, no cell is located.
- **FR-007**: Note matching MUST treat a note present on one side and not the other as a change, counted per lane and
  bar as the larger of removed and added; a note whose onset moved by at most a thirty-second (configurable) with the
  same pitch, length and velocity counts as unchanged.
- **FR-008**: The gate reasons MUST be, in this order, each `chart.gate.<name>`:
  `range` (v4 has an out-of-range note), `parse` (v4 has a chart reading error), `hook` (a hook-return break in the
  given MG-3687 lock-check record), `chord_track` (the chord track differs: a chart's CHORDS lines in order, a MIDI's
  imported chord list), `lanes` (the lanes (name, program, channel) or the lanes holding notes differ), `register` (a
  pitched lane's median pitch differs by more than 5 semitones), `note_count` (a lane's notes in a section differ by more
  than 15% of v1's count plus a slack of 1), `onset_shift` (a note keeps its pitch but its onset moves by more than a
  thirty-second in a bar that is not located for its lane), `unlocated_edits` (changes outside located cells above 5% of
  v1's notes), `fault_rise` (a configured family's v4 count above v1's: clash, wrong_chord, clutter, stab), `range_term`
  (an old range term's value below P5 for a lower side, above P95 for an upper side). The limits are configurable in the
  rules file. A reason whose input is missing (no families configured, no lock-check record, no v1) is `not_measured`.
- **FR-009**: Located fault families MUST come only from the rules file (parameters, lane classes, on/off), with the
  exemptions of User Story 3, and the stab family MUST count only lanes declared in an optional plan file
  (`mg.target.plan/1`, which may also name blues or dorian sections). Counting units: a clash is one fault per lane pair
  and bar where two notes of the listed classes sound together for at least the minimum length, at the bar where the
  later starts; a wrong-chord note one per lane and bar; a clutter beat is a beat with at least one sixteenth on which
  the minimum number of listed lanes start a note, and a run of at least the minimum number of consecutive clutter beats
  gives one fault per bar it touches; a stab fault one per lane and bar; a range fault one per out-of-range note (lanes
  whose role and program are known); a parse fault one per chart error (song level); a hook-return fault one per
  changed hook occurrence.
- **FR-010**: The report (`mg.target.check/1`) MUST carry the rules file's id, version and sha256, each input's sha256,
  and MUST be byte-identical for identical inputs.
- **FR-011**: `midigenesis target score FILE` MUST report one song's CHART (`mg.target.score/1`) with the gate reasons
  that need no v1.
- **FR-012**: Exit codes: 0 PASS (or score written), 5 FAIL, 2 usage error, 3 input or rules error.
- **FR-013**: The acceptance script MUST gain an opt-in switch (`--target-rules FILE`, with `--target-plan` and
  `--target-hook-check`) that runs the check on the original and final charts with the contract's dialect, records the
  report and adds a cause on FAIL; without the switch nothing changes, including the rule hashes.
- **FR-014**: A synthetic default rules file MUST ship under `resources/` labelled synthetic, with no corpus values.

### Key Entities

- **CHART rules file**: threshold, graded terms, old range terms, gate limits, fault families.
- **Graded term**: one metric with a side and four percentiles; its score is 0..1.
- **Gate reason**: a named check with a status (pass, fail, not_measured) and details.
- **Located fault**: a family, a bar, one or more lanes and a detail.
- **Report**: CHART for v1 and v4, the verdict, terms, gate reasons, faults and hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted term shape (lower, upper, at and beyond the bad bound, flat past the good bound, between)
  gives its exact score to 1e-12.
- **SC-002**: The threshold test passes at exactly the threshold and fails just below it.
- **SC-003**: Each of the 11 gate reasons fires on its planted case with CHART 0, and the matching in-limit case does not.
- **SC-004**: Each fault family and each exemption gives its exact planted count.
- **SC-005**: Two runs on the same inputs give byte-identical reports; every report names the rules file's sha256.
- **SC-006**: The core stays free of Qt and of network access; no check step reads a corpus.
- **SC-008**: Two synthetic genres with different term lists, sides and exclusions give their own CHART on the same song, and
  a genre mismatch is refused.
- **SC-007**: One title's check finishes in under 10 seconds for a typical title (about 3 minutes, 27 lanes).

## Assumptions

- Real percentiles, threshold and family parameters come later (target dialogue round 10, corpus folds 1-4) as a new
  rules file; the shipped file is synthetic and labelled so.
- The graded profile is kept in its own files and schema, not inside the MG-3706 range code (unmerged branch, a different
  one-sided score shape and its own gate machinery); the schema is simple enough for that code to read later.
- Notes counted by the lanes, note-count and unlocated-edit checks are all sounding notes (drum lanes included); the
  register check and the pitched families skip drum lanes.
- Bars and beats follow the song's metre map; beats 1 and 3 mean quarter positions 0 and 2 of a 4/4 bar, and in other
  metres the first beat and the half bar.
- A section is a chart SECTION; for MIDI without sections, the whole song is one section.
- Lanes are identified by track name.
- Whether this CHART may be an optimisation target is outside this check (the Lakh rule's gameability check and the
  owner's decisions decide); the check only computes it.
