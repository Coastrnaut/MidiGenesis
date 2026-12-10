# Feature Specification: Finding type, location format and actual-event checks

**Feature Branch**: `round8/mg-1054-1058-findings` (group G13; spec folder
`specs/1054-mg-1054-finding-type-location-format-actual`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1054 (Round 8, handle F13-a, group G13, wave 3). Plan entry "MG-1054 — F13-a" in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §R8F13 and §6 "F13
acceptance references" (R8F13-AC01..AC06, R8F21-AC06). Folds from `docs/lab/engineering/rounds/round8/planning/fold-register.md`
rows 43-45: REV-12 item 1 (R12 = `docs/lab/research-review-audit/rev12-construct-checks.md` §3.1 on
`origin/research/paper`), FB-029 (`docs/lab/paper/findings-backlog.md` at c26ed7ecb) and P06 D5/D6
(`docs/lab/research-review-audit/mg1106-port-rules-goldens.md` at 3c4062bd6 §6). Predecessors MG-1010 (musical
baseline: parity arm), MG-1018 (resources tree), MG-1023 (error convention), MG-1032 (simple-id checks without regex),
MG-1037 (independent SMF oracle contract). Implementation starts only after the lead reports MG-1032 and MG-1037 done.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (no blocking questions); recorded as lead-reviewable
decisions in the commit.

- Q: Are findings a new section of the existing adherence document or a separate document? → A: A separate
  `midigenesis.findings/1` document built by its own function; `midigenesis.adherence/1` is unchanged except the
  FR-006 key field, and findings reach the CLI only through MG-1055's opt-in `--findings`.
- Q: Which existing outputs take the FR-006 key-verdict change? → A: Only the adherence instrument's
  `score_vs_plan.key` field (and the `scoreVsTargets` route that reuses it). The lab attribute verdict ports
  (`studio lab attributes`, e56/e57/e63 rules) stay byte-identical: they are ports of registered scripts and read the
  realised key text, not the instrument's pass flag.
- Q: Does a small but non-zero margin between the best and runner-up key make the key ambiguous? → A: No. Only a tie
  (within 1e-9, P06 D7) or a third-degree share below 5% makes it `ambiguous`; the margin is always reported as a
  number so readers can judge it.
- Q: How many per-note findings may one check emit? → A: At most 100 per code; past that one advisory
  `findings.truncated` finding carries the code and the number left out, so output stays bounded and deterministic.
- Q: Which tracks count as pitched for the key, register and pitch checks? → A: Every track whose role is not Drums
  or Percussion and whose channel is not the GM percussion channel (the existing key-estimate rule), muted tracks
  included.

## User Scenarios & Testing *(mandatory)*

The users are a person checking a generated song against what they asked for, the AI roles and agents that call the
adherence route (CLI, studio, MCP), and the later inspector (MG-1055), hook (MG-1056) and repair (MG-1057) features,
which all consume the same finding records.

### User Story 1 - Findings name the actual notes and where they are (Priority: P1)

A person asks for "D minor, bass between E1 and C3" and gets a song. They want each problem stated as one finding: what
was asked, what the notes actually do, whether it is a hard failure or advice, and exactly where (track, bar, beat,
tick, note ids), not a single score.

**Why this priority**: every other G13 feature (inspector, hook checks, repair) consumes this record and location
format; without it nothing downstream can point at a note.

**Independent Test**: build a song in memory with planted out-of-range bass notes; run the finding checks; compare
every finding's code, severity, status and location with a hand-written expected list.

**Acceptance Scenarios**:

1. **Given** a brief with an explicit bass range 28..48 and a Bass track with two notes at pitch 52 (bar 3 beat 1 and
   bar 5 beat 3), **When** the checks run, **Then** exactly one hard `register.out_of_range` finding per offending
   note is reported, each with the track index, role, 1-based `bar.beat.tick` position, tick span and note id, and
   in-range notes produce no finding (R8F13-AC03).
2. **Given** the same song and no explicit range in the brief, **When** the checks run, **Then** notes outside the
   role's default register are reported only as advisory `register.outside_default` findings (style suggestion stays
   advisory, R8F13-AC03 negative).
3. **Given** a track with role Percussion or Drums on a channel other than the GM percussion channel while the brief
   requires a percussion role, **When** the checks run, **Then** a hard `role.channel` finding names that track.

---

### User Story 2 - The key verdict comes from the notes, never from metadata (Priority: P1)

A plan says D minor and the declared key metadata says D minor, but the notes are deliberately in another key. The
check must read the notes, say how sure it is, and never pass on metadata alone (R8F13-AC01, R8F21-AC06).

**Why this priority**: REV-12 found the realised-key verdict passes C major on empty input; eight registered primaries
depend on it.

**Independent Test**: hand-computed fixtures K0, K-flat, K1, K2, K-tie (P06 §6) and an FB-029 drone fixture, each
with a stated target key; compare status, realised key, tie set and margin with the hand values.

**Acceptance Scenarios**:

1. **Given** a song whose key metadata is D minor and whose notes are an E-major scale, **When** the key check runs
   with target D minor, **Then** the finding is hard, status `violated`, actual "E major" from the notes, evidence
   `notes`, and the metadata key is reported separately as `declared` without affecting the verdict.
2. **Given** K0 (drums only) or K-flat (12 chromatic notes of equal duration) and target C major, **When** the key
   check runs, **Then** status is `not_estimable` with reason `empty` or `flat_distribution` (never `met`) (REV-12
   item 1, P06 D5).
3. **Given** K-tie (C, E, G# whole notes; C, E and Ab major tied) and target C major, **When** the key check runs,
   **Then** status is `ambiguous`, the tied keys are listed, and the target is reported as one of the tied readings
   (P06 D6: the legacy argmax is never read).
4. **Given** K2 (white keys) and target D dorian, **When** the key check runs, **Then** status is `violated` because
   the realised tonic C differs from D even though the pitch-class sets agree (REV-12: modal tonic checked); with
   target C ionian the status is `met`.
5. **Given** a D/A drone with 2% of its duration on F (FB-029), **When** the key check runs with target D minor,
   **Then** status is `ambiguous`, tonic D, mode `undecided`, and the third-degree share is reported.

---

### User Story 3 - Tempo and metre come from the realised event map (Priority: P1)

Metadata says 128 BPM in 4/4 but the tempo map changes to 140 at bar 9 and the metre to 3/4 at bar 13 (R8F13-AC02).

**Independent Test**: a song with a hand-written tempo/meter map and an expected tick table; compare each finding's
bar and tick with the table.

**Acceptance Scenarios**:

1. **Given** target tempo 128 and a map 128 (tick 0) then 140 at bar 9, **When** the tempo check runs, **Then** one
   hard `tempo.mismatch` finding is located at bar 9 tick 15360 (480 PPQ, 4/4) with actual 140.
2. **Given** target metre 4/4 and a 3/4 change at bar 13, **When** the metre check runs, **Then** one hard
   `metre.mismatch` finding is located at bar 13 with its start tick from the expected table.
3. **Given** a song that carries no explicit tempo (imported with no tempo event) and a brief that states no tempo,
   **When** the checks run, **Then** the tempo finding has status `not_stated` and the actual value is labelled
   `default` (120 BPM), never presented as a requested or measured tempo.

---

### User Story 4 - Form is checked against the actual note extent (Priority: P2)

The brief asks for intro 4 bars, verse 8, chorus 8 (20 bars). The notes stop at bar 16 or run on to bar 24
(R8F13-AC04).

**Acceptance Scenarios**:

1. **Given** requested 20 bars and the last note ending in bar 16, **When** the form check runs, **Then** a hard
   `form.truncated` finding gives the requested and actual bar counts and the location of the last sounding event.
2. **Given** requested 20 bars and notes running to bar 24, **Then** a hard `form.extra_bars` finding is located at the
   first event after bar 20.
3. **Given** a section whose brief entry allows silence (`silent: true`, the intro), **When** no track has a note in
   it, **Then** no finding is reported for it; a section required to hold a role that has no note in it gives a hard
   `form.required_role_missing` finding located at that section (negative).

---

### User Story 5 - Ambiguous requests and intentional chromaticism are not invented failures (Priority: P2)

A brief says only "dark and moody" (R8F13-AC05). A jazz brief has chromatic passing notes (R8F13-AC06).

**Acceptance Scenarios**:

1. **Given** a brief with a mood prompt only, **When** the checks run, **Then** key, tempo and metre findings have
   status `not_stated` with the realised value and the label `default` or `estimated`; no hard finding is produced for
   a requirement the brief never stated.
2. **Given** a brief with an unknown field (an unsupported command), **When** it is read, **Then** the existing
   `adherence.brief.field` error names the field (unchanged behaviour, negative of AC05).
3. **Given** a C-major brief with `chromaticism: passing` and a melody with chromatic passing notes (approached and left
   by step of at most 2 semitones, at most one beat long), **When** the scale check runs, **Then** those notes produce
   one advisory `pitch.chromatic_passing` finding with status `met` (counted, not invalid); a non-passing out-of-key
   note produces an advisory `pitch.out_of_key` finding.
4. **Given** the same jazz brief and a planted note outside an explicit role range, or a note on an explicitly
   excluded pitch class, **Then** a hard finding is still reported (hard bounds enforced, AC06 negative).

### Edge Cases

- Empty composition (no tracks): every note-based check returns `not_estimable` with reason `empty`; no crash.
- Brief absent for a field: status `not_stated`, never `violated`.
- A note that starts before bar 1 of a section and ends inside it is located at its start tick.
- Songs at PPQ other than 480: positions are computed from the song's own time map.
- Tempo map with tempo events at the same tick: the last event at that tick is the realised one (same rule as the time
  map); the location is that tick.
- Many offending notes: one finding per note up to 100 per code, then one advisory `findings.truncated` finding with
  the count left out; output order is deterministic (check order, then track, then tick, then note id).
- Out-of-range note on a muted track: still reported (the file contains it).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The analysis library MUST define one finding record with: `code` (dotted lower-case identifier),
  `severity` (`hard` or `advisory`), `status` (`met`, `violated`, `ambiguous`, `not_estimable`, `not_stated`),
  `requested` text, `actual` text, `evidence` (`notes`, `event_map`, `metadata`, `default`), optional numeric
  `confidence`, a `location` and a one-line `message`. There is no aggregate or universal score in the finding set.
- **FR-002**: The location format MUST carry: track index (-1 when song-wide), track name, role name, 1-based bar,
  1-based beat, tick within beat (the `bar.beat.tick` text of the existing position format), start tick, end tick
  (exclusive), section label when the location lies in a declared section, and the sorted note ids. Its one-line text
  form is `T<track>:<bar.beat.tick>` (song-wide: `song:<bar.beat.tick>`), followed by ` [<start>,<end>)`. A
  song-wide finding (key, unstated fields, `role.missing`, length) has track -1 and the span [0, song end tick), where
  the song end tick is the latest note end (0 for an empty song).
- **FR-003**: Findings MUST serialise to deterministic JSON (`midigenesis.findings/1`): a `findings` array in the
  order of FR-004 and a `counts` object with the number of findings per severity and status; byte-identical across
  runs on the same input.
- **FR-004**: The checks MUST run in the fixed order key, tempo, metre, register/role, form, pitch; inside a check,
  findings are ordered by track index, then start tick, then note id. A check emits at most 100 findings per code and
  then one advisory `findings.truncated` finding naming the code and the number left out.
- **FR-005 (key, AC01/AC06)**: The key check (code `key.mismatch`, hard when the brief states a key) MUST use only
  the notes-only key estimate (the chord map and declared key
  are never read for the verdict). Rules: undefined estimate → `not_estimable` with the estimate's reason; tie set with
  more than one key → `ambiguous` with the tied keys listed; third-degree share below 5% (share = histogram weight on the
  realised tonic's minor and major third, tonic + 3 and tonic + 4 semitones, divided by the total histogram weight,
  using the estimate's own weighted histogram: duration, Bass-role notes x2) → `ambiguous`, mode `undecided`, tonic reported (FB-029); otherwise for a major-family or
  minor-family target: `met` when tonic and family equal, else `violated`; for any other mode: `met` only when tonic
  equal AND scale pitch-class set equal (REV-12 modal tonic). Confidence is the estimate's correlation and the margin
  to the runner-up is reported. A declared (metadata) key different from the realised one is reported in the same
  finding's message and `declared` field and never changes the status.
- **FR-006 (key verdict in the instrument)**: The existing adherence instrument's notes-only key verdict MUST stop
  passing on an undefined estimate: on undefined input its key field reports `pass: false` with `status:
  not_estimable` and the reason (`empty` or `flat_distribution`); on a tie it reports `status: ambiguous`, reason `tie` and the tied keys
  (`tied_keys`, empty otherwise); a third-poor estimate reports `status: ambiguous`, reason `third_poor`; on a defined untied
  estimate the existing rule applies plus the modal tonic check of FR-005, with `status: met|violated`.
- **FR-007 (tempo/metre, AC02)**: The tempo check MUST compare the stated tempo with every tempo event of the realised
  map (within 0.5 BPM) and report one hard `tempo.mismatch` finding per deviating event located at its tick; the metre
  check likewise per meter change at its bar. When the brief states no tempo, the tempo finding is `not_stated` and,
  when the song carries no declared tempo, its actual value is labelled evidence `default`.
- **FR-008 (register/role, AC03)**: Briefs MAY state per-role ranges (`role_ranges: [{role, low, high}]`, MIDI
  0..127, low <= high). A note of a track with that role outside the range gives one hard `register.out_of_range`
  finding per note. Without an explicit range, notes outside the role's default register give advisory
  `register.outside_default` findings. A required Drums or Percussion role whose track is not on the GM percussion
  channel gives a hard `role.channel` finding. A role the brief requires anywhere in the song with no track of that
  role holding a note gives a hard song-wide `role.missing` finding.
- **FR-009 (form, AC04)**: When the brief states sections or a length in bars, the form check MUST compare the
  requested bar count with the actual note extent (last note end) and report `form.truncated` (actual extent ends
  more than one bar early) or `form.extra_bars` (an event starts at or after the requested end), located at the last
  or first offending event. A brief section MAY carry `silent: true`; a silent section never yields a finding for
  being empty; a section's `required_roles` with no note of that role starting in it gives a hard
  `form.required_role_missing` finding located at the section.
- **FR-010 (ambiguous request, AC05)**: A field the brief does not state MUST yield at most a `not_stated` finding with
  the realised value labelled `default` or `estimated`; no hard finding is produced for an unstated requirement.
  Unknown brief fields keep the existing refusal.
- **FR-011 (chromaticism, AC06)**: Briefs MAY state `chromaticism` as `none` (default), `passing` or `free`. With a
  stated key, out-of-key notes of pitched tracks are classified: passing (approached and left by step of at most 2
  semitones within the same track, duration at most one beat) or other. Under `passing`, passing notes are counted in
  one advisory `pitch.chromatic_passing` finding with status `met`; under `free`, all out-of-key notes are counted in
  that finding; other out-of-key notes give advisory `pitch.out_of_key` findings. Out-of-key notes are never hard.
  Explicitly excluded pitch classes (hard `pitch.excluded_class`, one per note) and explicit role ranges remain hard
  under every setting.
- **FR-012**: The checks MUST be read-only, deterministic and offline, live in the Qt-free core library, and reuse the
  existing brief parsing, structure adherence and key estimate; they add no metric to the metric registry.
- **FR-013**: The brief parser MUST refuse invalid new fields with the existing codes: `adherence.brief.type` (wrong
  JSON type), `adherence.brief.value` (role unknown, range outside 0..127 or low > high, chromaticism value unknown).
- **FR-014**: Existing adherence output (`midigenesis.adherence/1`) other than the FR-006 key field MUST stay
  byte-identical on inputs that use none of the new brief fields.

### Key Entities

- **Finding**: one checked statement about the actual song: code, severity, status, requested, actual, evidence,
  confidence, location, message, optional extra fields (tied keys, margin, declared key, third share, count).
- **Location**: where a finding applies: track, role, position (bar.beat.tick), tick span, section, note ids.
- **Finding request**: the normalised brief items the checks use: key, tempo, metre, length and sections (with
  `silent`), role ranges, required roles, excluded pitch classes, chromaticism.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the six acceptance fixtures (AC01..AC06) every expected finding is reported with the exact code,
  severity, status and location of the hand-written expected list, and no unexpected finding appears (0 extra, 0
  missing).
- **SC-002**: On the P06 key fixtures K0, K-flat, K1, K2, K-tie and the FB-029 drone, the key status equals the hand
  table in 6 of 6 cases, and no fixture with an undefined estimate reports `met`.
- **SC-003**: Two runs over the same input give byte-identical findings JSON.
- **SC-004**: Inputs using no new brief field give byte-identical `midigenesis.adherence/1` documents before and after
  the change, except the instrument key field of FR-006 (checked on the existing adherence tests).
- **SC-006 (evidence)**: SC-001..SC-003 and SC-005 are shown by the CTest `core.findings`
  (tests/core_standalone/findings_check.cpp, log line `findings_check: OK`); SC-004 by the existing adherence tests
  (`core.brief_adherence`, `cli.adherence`, `cli.r6_studio_adherence`, `core.r6_adherence*`) in the targeted run log.
- **SC-005**: Every hard finding carries a location with a valid track or `song` scope and a tick span inside the
  song (100% of hard findings).

## Assumptions

- Hand values for the key fixtures are copied from P06 §6 and R12 §3.1 verbatim; research owns them.
- The 5% third-share threshold for FB-029 is a documented default (the 2% fixture must be ambiguous; MG-736 fixtures
  with a clear third keep their verdicts).
- The default register of a role is the existing arrangement role window (Bass E1..E3, Lead/Winds/Brass G3..A5,
  Piano/Chords/Guitar/Other A2..G5, Pad/Strings A2..G6, Arpeggio E3..G6); Drums and Percussion have none and are
  skipped by the advisory register check.
- The `bar.beat.tick` position text is the existing MG-513 format (1-based bar and beat, 0-based tick).
- The new brief fields are additive; the brief schema id stays `midigenesis.brief/1`.
- Surfacing findings in the inspector and an opt-in CLI flag are MG-1055; repair is MG-1057; hooks are MG-1056.
