# Feature Specification: v4 per-title pass check (G target, guards, optional located fault count F)

**Feature Branch**: `feat/mg-3715-v4-fault-target`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-3715 "Located fault count (F) and v4 per-title pass check" (owner decision 268: "when its
finished we need to implemenet a plan to target the metric like we did with the 90 for the edits before for v3"). The
lead's steer of 2026-12-18 makes G, research's damage-validated graded tail, the pass target. Research's ruling of
2026-12-18: F is not a target; each F family is a guard (its v4 count may not rise above v1's), and range and parse
faults must be 0 on v4. Background: the target dialogue rounds 1-6 (outside the repository).

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: Which cells count as located when no F rules file and no located-cells file are given? → A: None; every edit is
  unlocated, so the 5% unlocated-edit cap and the onset-shift guard apply to the whole song.
- Q: In what order are the failing codes listed? → A: target.term_unknown, target.below_threshold, target.term_drop,
  then the guards in FR-007..FR-013 order (unlocated_edits, chord_track, lanes, register, note_count, onset_shift,
  chart_floor or chart_floor_missing).
- Q: Does a term that is unknown on v1 but known on v4 count as a drop? → A: No; an unknown v1 term scores 0, so only
  v4's unknown is a failure (target.term_unknown).
- Q: How does F enter the verdict (research ruling, relayed by the lead)? → A: F is not a target. Each family's v4 count
  may not rise above v1's, and v4's range and parse counts must be 0; F rules stay optional (without them these guards
  are not_measured).
- Q: How fast must one title's check be? → A: Under 10 seconds for a typical title (about 3 minutes, 27 lanes) on the
  Windows development machine; the check makes no network access and starts no other program.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Decide whether one title's v4 edit passes (Priority: P1)

Music (or an agent working for Music) has a title's v1 song and a proposed v4 edit of it. It runs one command with the
G rules file and gets PASS or FAIL, the composite, every term's score and gap to 1, every guard's result and the sha256
of each rules file. A v4 edit is credited only on PASS, the way v3 edits were credited only above CHART 0.90.

**Why this priority**: this is the per-title bar that v4 edits target (decision 268); without it there is no target.

**Independent Test**: planted v1/v4 pairs with a planted G rules file give the expected composite, term scores and
verdict.

**Acceptance Scenarios**:

1. **Given** a G rules file whose terms all score 1 on v4 and v4 differs from v1 only inside the allowed limits,
   **When** the check runs, **Then** the verdict is PASS and the exit code is 0.
2. **Given** v4's composite equals the threshold exactly, **When** the check runs, **Then** the threshold part passes
   (composite ≥ threshold); one step below it fails with `target.below_threshold`.
3. **Given** v4 raises the composite but one term's score falls below its v1 score by more than the tolerance,
   **When** the check runs, **Then** the verdict is FAIL with `target.term_drop` naming the term.
4. **Given** the same inputs twice, **When** the check runs twice, **Then** both reports are byte-identical.

---

### User Story 2 - Refuse gaming edits (Priority: P1)

A v4 edit that raises the composite by deleting, moving, re-voicing or re-labelling music instead of fixing it is
refused, each with its own refusal code, whatever its composite.

**Why this priority**: decision 243 (the v3 threshold chase hurt the music); the guards are what keep this bar honest.

**Independent Test**: one planted gaming edit per guard is refused with exactly that guard's code, and an otherwise
identical edit inside the limit is not.

**Acceptance Scenarios**:

1. **Given** v4 changes more than 5% of v1's notes outside the located cells, **Then** `target.guard.unlocated_edits`.
2. **Given** v4's chord track differs from v1's in any byte, **Then** `target.guard.chord_track`.
3. **Given** v4 empties, adds, renames or re-programs a lane, **Then** `target.guard.lanes`.
4. **Given** a lane's median pitch moves more than 5 semitones from v1 (for example a whole-lane octave move),
   **Then** `target.guard.register`.
5. **Given** a lane's note count in a section moves more than 15% from v1, **Then** `target.guard.note_count`.
6. **Given** a note's onset moves more than a thirty-second outside the located bars, **Then** `target.guard.onset_shift`.
7. **Given** v1 and v4 CHART values with v4 below v1, **Then** `target.guard.chart_floor`.

---

### User Story 3 - Located faults F as no-rise guards (Priority: P2)

With an F rules file, the check also lists located faults per lane and bar on v1 and v4 (pitch-class clash, hook-return
break, wrong-chord note, shared-onset clutter, horn stab written as a line, out-of-range note, parse failure). F is not
a target (research ruling, 2026-12-18): each family's v4 count may not rise above v1's (`target.guard.fault_rise`), and
v4 must have no out-of-range note (`target.guard.range`) and no parse failure (`target.guard.parse`). v1's located
faults mark the cells where edits are "located".

**Why this priority**: the prototype showed the drafted clash, clutter and stab rules fire on most released songs; the
families may change in round 10, so they stay pluggable, rule-defined and used only as no-rise guards.

**Independent Test**: one planted fixture per fault kind and per exemption gives an exact count.

**Acceptance Scenarios**:

1. **Given** two comping lanes sounding a minor second apart for a sixteenth or more, **Then** one clash fault at that
   bar and lane pair; **Given** the same over a dominant-7 chord with the upper note a b9, #9 or 13, **Then** none;
   **Given** either note shorter than a sixteenth, **Then** none.
2. **Given** an MG-3687 lock-check record listing a changed hook occurrence, **Then** one hook-return fault at that lane
   and section.
3. **Given** a bass note of a quarter or longer on beat 1 that is not a chord tone, **Then** one wrong-chord fault;
   **Given** it is a half step into the next chord tone starting within an eighth after it ends, or a b3 over a major
   chord in a section marked blues or dorian, **Then** none.
4. **Given** three comping lanes sharing a sixteenth onset on two consecutive beats, **Then** clutter; **Given** three
   lanes playing complementary (hocket) onsets, **Then** none.
5. **Given** a declared stab lane with a note longer than the stab length, **Then** one stab fault; the same note in an
   undeclared lane, **Then** none.
6. **Given** a note outside its instrument's catalogued range, **Then** one range fault; **Given** a chart with a
   reading error, **Then** one parse fault per error.
7. **Given** F rules and a v4 with one more clash fault than v1 (all else equal), **Then** FAIL with
   `target.guard.fault_rise` naming clash; **Given** the same count as v1, **Then** that guard holds.
8. **Given** F rules and one out-of-range note in v4, **Then** FAIL with `target.guard.range` even when v1 had the same
   note; **Given** a v4 chart with a reading error, **Then** FAIL with `target.guard.parse`.

---

### User Story 4 - Use the check from the acceptance step (Priority: P2)

The review acceptance script gains an opt-in switch that runs the check on the original and the final chart and adds a
cause when it does not pass. Without the switch its output and verdicts are unchanged.

**Independent Test**: the script's help lists the switch; a run without the switch is unchanged; with it, a FAIL report
adds a cause.

**Acceptance Scenarios**:

1. **Given** the switch is not given, **Then** no check runs and no verdict field changes.
2. **Given** the switch and a failing pair, **Then** the verdict carries the check report and a cause starting
   `target check FAIL`.

### Edge Cases

- A term's metric is unknown (not measured) on v4: the term scores 0, is listed as unknown, and the check fails with
  `target.term_unknown`.
- A rules file with no terms, more than 8 terms, a repeated metric, percentiles out of order or an unknown side or
  schema is refused before any song is read (exit 3, `target.rules.invalid`).
- An unreadable input file or a chart that cannot be built is an input error (exit 3), never a FAIL.
- A lane silent in v1 and v4 is ignored by the register and note-count guards; a section with 0 notes in v1 refuses any
  added note in that lane-section (beyond the slack of FR-012).
- No CHART values given: the CHART floor is `not_measured` and does not refuse, unless the rules file requires it, in
  which case the check fails with `target.guard.chart_floor_missing`.
- A MIDI input has no declared chords: the chord-track guard compares the imported chord lists (both empty passes), and
  the wrong-chord and dominant-7 rules treat the notes as having no chord (no wrong-chord faults, no exemption).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The check MUST read a versioned G rules file (schema `mg.target.g-rules/1`) holding an id, a version, a
  provenance note, 1 to 8 terms (metric id, side `lower` or `upper`, P5, P25, P75 and P95), the pass threshold, the
  per-term drop tolerance and the guard limits. Percentile and threshold values come only from this file; nothing is
  computed from any corpus at check time.
- **FR-002**: A lower-side term MUST score 0 at or below P5, 1 at or above P75 and (value − P5)/(P75 − P5) between; an
  upper-side term MUST score 0 at or above P95, 1 at or below P25 and (P95 − value)/(P95 − P25) between. Values past
  P75 (lower side) or below P25 (upper side) earn no extra credit.
- **FR-003**: Term values MUST be the same per-song metric values that `midigenesis analyze --all` reports for the same
  song; a chart is measured as the MIDI file `midi-export` writes for it.
- **FR-004**: The composite MUST be the mean of the term scores. Each term's report MUST give its value, score and gap
  to 1 for v1 and v4.
- **FR-005**: The verdict MUST be PASS only when the v4 composite is ≥ the threshold, no v4 term score is below its v1
  score by more than the tolerance, no term is unknown on v4, every guard holds and the CHART floor holds (or is not
  measured and not required). Otherwise FAIL, with every failing code listed in this order: target.term_unknown,
  target.below_threshold, target.term_drop, target.guard.unlocated_edits, target.guard.chord_track, target.guard.lanes,
  target.guard.register, target.guard.note_count, target.guard.onset_shift, target.guard.chart_floor (or
  target.guard.chart_floor_missing), target.guard.fault_rise, target.guard.range, target.guard.parse. An unknown v1
  term scores 0 and never causes target.term_drop.
- **FR-006**: Located cells MUST be the union of the (lane, bar) cells of v1's located faults (when F rules are given)
  and of an optional located-cells file (`mg.target.located/1`: lane name, first and last bar). With neither, no cell
  is located.
- **FR-007**: `target.guard.unlocated_edits` MUST refuse when note changes outside the located cells exceed the
  configured share (default 5%) of v1's notes. A change is a note present on one side and not matched on the other,
  counted per lane and bar as the larger of removed and added; a note whose onset moved by at most a thirty-second with
  the same pitch, length and loudness counts as unchanged.
- **FR-008**: `target.guard.chord_track` MUST refuse when the chord track differs: for charts, the text of every chord
  line in order; for MIDI, the imported chord list (symbol, start, length).
- **FR-009**: `target.guard.lanes` MUST refuse when the list of lanes (name, program, channel) or the set of lanes that
  hold notes differs from v1.
- **FR-010**: `target.guard.register` MUST refuse when a pitched lane's median pitch differs from v1's by more than the
  configured semitones (default 5).
- **FR-011**: `target.guard.onset_shift` MUST refuse when a note keeps its pitch but its onset moves by more than a
  thirty-second (configurable) in a bar that is not located for its lane.
- **FR-012**: `target.guard.note_count` MUST refuse when a lane's note count in a section differs from v1's by more than
  the configured share (default 15%) of v1's count, with a configurable whole-note slack (default 1).
- **FR-013**: `target.guard.chart_floor` MUST refuse when given CHART values show v4 below v1; with no values it is
  `not_measured`, or `target.guard.chart_floor_missing` when the rules file requires the floor.
- **FR-014**: With an F rules file (`mg.target.f-rules/1`), the check MUST report located faults (kind, bar, lanes,
  detail) for v1 and v4, with counts per kind, from detectors whose parameters, lane classes and on/off switches come
  only from that file: pitch-class clash, hook-return break (from an MG-3687 `mg.chart.lock-check/1` record), wrong-chord
  note, shared-onset clutter, stab written as a line, out-of-range note and parse failure. With F rules, three more
  guards apply: `target.guard.fault_rise` refuses when any family's v4 count (clash, wrong-chord, clutter, stab,
  hook-return) is above v1's; `target.guard.range` and `target.guard.parse` refuse when v4 has any out-of-range or parse
  fault. A family switched off in the rules file is `not_measured`. Without F rules the three guards are
  `not_measured` and never refuse. F is never a target: fewer faults than v1 earn nothing.
- **FR-015**: The clash, wrong-chord, clutter and stab detectors MUST apply the exemptions of User Story 3 when the rules
  file switches them on, and the stab detector MUST count only lanes declared as stab lanes in an optional plan file
  (`mg.target.plan/1`, which may also name blues or dorian sections). Counting units: a clash is one fault per lane
  pair and bar where two notes of the listed classes sound together for at least the minimum length, at the bar where
  the later of the two starts; a wrong-chord note is one fault per lane and bar; a clutter beat is a beat with at least
  one sixteenth on which the minimum number of listed lanes start a note, and a run of at least the minimum number of
  consecutive clutter beats gives one fault per bar it touches (lanes: those that started notes on those sixteenths);
  a stab fault is one per lane and bar; a range fault is one per out-of-range note; a parse fault is one per chart
  error diagnostic (bar 0, song level); a hook-return fault is one per changed hook occurrence.
- **FR-016**: The report (`mg.target.check/1`) MUST carry each rules file's id, version and sha256 and each input's
  sha256, and MUST be byte-identical for identical inputs.
- **FR-017**: `midigenesis target score FILE` MUST report one song's terms, composite and (with F rules) faults, without
  guards or verdict.
- **FR-018**: Exit codes: 0 PASS (or score written), 5 FAIL, 2 usage error, 3 input or rules error.
- **FR-019**: The acceptance script MUST gain an opt-in switch (`--target-rules FILE`) that runs the check on the
  original and final charts with the contract's dialect and the two recorded CHART scores, records the report and adds a
  cause on FAIL; without the switch nothing changes.
- **FR-020**: Synthetic default rules files MUST ship under `resources/` labelled synthetic; they hold no corpus values.

### Key Entities

- **G rules file**: the versioned target definition (terms with percentiles, threshold, tolerance, guard limits).
- **F rules file**: the versioned fault family set (detectors with parameters, lane classes).
- **Term**: one metric with a side and four percentiles; its score is 0..1.
- **Guard**: a v1-to-v4 diff rule with a refusal code and a status (pass, refused, not_measured).
- **Located fault**: a kind, a bar, one or more lanes and a detail; located cells are its (lane, bar) pairs.
- **Report**: the per-title result with verdict, codes, terms, composite, guards, faults and hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every planted term shape (lower, upper, below the bad bound, flat past the good bound, in between) gives
  its exact score to 1e-12.
- **SC-002**: The threshold boundary test passes at exactly the threshold and fails just below it.
- **SC-003**: Each of the 10 guards (7 diff guards and the 3 F guards) refuses its planted gaming edit with its own code, and the matching in-limit edit
  passes that guard.
- **SC-004**: Each fault kind and each exemption gives its exact planted count.
- **SC-005**: Two runs on the same inputs give byte-identical reports; every report names each rules file's sha256.
- **SC-006**: The core stays free of Qt and of network access; no check step reads a corpus.
- **SC-007**: One title's check finishes in under 10 seconds for a typical title (about 3 minutes, 27 lanes).

## Assumptions

- Real percentiles, threshold, tolerance and F parameters come later (target dialogue round 10, corpus folds 1-4) as new
  rules files; the shipped files are synthetic and labelled so.
- "Notes" counted by the guards are sounding notes of all lanes (drum lanes included for the lane, note-count and
  unlocated-edit guards; excluded from the register guard and from the pitched F detectors).
- Bars and beats follow the song's metre map; beats 1 and 3 mean quarter positions 0 and 2 of a 4/4 bar, and in other
  metres the first beat and the beat at half the bar.
- A section is a chart SECTION; for MIDI without sections, the whole song is one section.
- Lanes are identified by track name; chart lanes by their dialect track names.
- CHART values for the floor are supplied by the caller (the acceptance script reads them from its own scores); the
  cross-genre range CHART (MG-3706) is not yet in the product.
- The acceptance script's switch is the only change to Python, and it stays a thin call to the product command.
