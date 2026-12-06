# Feature Specification: sep/1 voice separation in the realised-notes cadence checker (seam deviation 3)

**Feature Branch**: `spec/mg-890-sep1` (spec directory `specs/890-mg-890-sep-1-voice-separation-in-the-realised-notes`)

**Created**: 2026-12-06

**Status**: Draft (specify..analyze only; implement waits for the owner's approval of seam deviation 3)

**Input**: User description: "MG-890: the realised-notes cadence checker (MG-753) marks a song `diagnostic_polyphonic`
when a track overlaps itself, although theory definitions version 2 V7 defines `sep/1` voice separation for pop
textures; MG-877 implements V7 only in the located voice-leading checkers. Apply `sep/1` to the cadence checker so a
chord track separated by `sep/1` keeps the song in scope, behind the definitions version (version 1 results
byte-identical), with the separation version recorded in the report. This changes a seam measure
(`seam.cadence_at_boundary` reads this checker), so it needs seam deviation 3 with OWNER approval recorded before
implementation, and it is on the freeze path (it merges before MG-769). MG-785's run of record (E17) waits on this
feature. Research's binding conditions apply. Qt-free core."

## Context

- MG-753 (recorded, pass) is the located cadence checker. Its FR-018 (research ruling M10) puts a song in the
  diagnostic scope `diagnostic_polyphonic` when any voice track has two overlapping notes, "until MG-874 item 2 (a
  declared, versioned voice-separation step for polyphonic pad tracks) lands". Findings in that scope are diagnostics,
  never verdicts.
- MG-874 landed that step as text: theory definitions version 2 (`docs/lab/engineering/rounds/round6/contracts/
  theory-definitions-v2.md`, frozen, sha256 202eeebd3eed9754cdf9ac4f4ea516669e3fd41d6cd655d8864bad4d50ab4760), section
  V7, defines `sep/1`: "a polyphonic pad track (overlapping notes in one track) is split before any rule runs. At each
  onset in the track the sounding notes are ranked by pitch, highest first; rank k is line k (k = 1, 2, ...). The lines
  take the track's place in role order, highest first. Every finding on a separated line records `separation:
  "sep/1"` in its evidence." MG-877 implements V7 in the located voice-leading checkers only; nothing applies it to the
  cadence checker.
- MG-756 (seam metrics, frozen before the boundary-aware engines) reads the realised cadence report's scope as
  `cadence_scope`; its consumer rule keeps `diagnostic_polyphonic` boundaries out of E17 primaries. MG-885 (seam
  deviation 2, owner-approved 2026-12-06) made the quantisation guard onset-only. Research's census on the MG-885 build
  (default-mode output only; `docs/lab/eng-support/redteam-verification.md` on research/paper) found 0 of 24 R6-004
  songs unquantised and 14 of 24 `diagnostic_polyphonic` (chord parts in KEYS, GUITAR, PIANO, PAD and CHORDS tracks),
  carrying 21 of the 25 defined cadence boundaries.
- The E17 deviation log (Paper v2, E17 row of 2026-12-06, "polyphonic scope") fixes, before any E17 run: (1) E17 waits
  for a declared voice-separation step (theory v2 `sep/1`) in the realised-notes cadence checker; with it the 14 songs
  return to scope and the primary keeps n = 24; (2) if the step has not shipped by the evidence build freeze (MG-769,
  R6-230), E17 is graded on the 10 `monophonic_tracks` songs only; (3) pooling the strata is never graded.
- The checker's code, the seam code and the seam contract are frozen by `seam-metrics.frozen.json` (deviation chain;
  M8: an entry recorded after a boundary-aware engine started needs `approved_by` naming the owner). MG-760 started
  2026-12-06T06:25:12Z, so this change is **seam deviation 3** and needs the owner's approval before any implementation
  commit. The owner has not approved it at the time of writing; this run covers specify..analyze only.
- Research's no-peek audit for deviation 3 passed on research/paper commit f78d630db
  (`docs/lab/eng-support/redteam-verification.md`, section "Seam deviation 3 (MG-890) no-peek audit"), cut-off about
  2026-12-06T17:50Z.

## Clarifications

### Session 2026-12-06

Autonomous run: each question resolved with the conservative recommended default (reversible lead decisions, fixed
from the V7 text, theory version 1 sections 2 and 11, the MG-875 reference reading RD-V2-6 and the R6-004 plans only;
none chosen from any observed checker or seam output).

- Q: How is `sep/1` selected? → A: A cadence checker option, "voice separation", with values none (default) and
  `sep/1`. The default leaves every report byte-identical to the report before this change; only `sep/1` changes
  anything. It is independent of the MG-885 quantisation guard option.
- Q: Which notes does `sep/1` separate, and how is a note's line fixed? → A: Every voice track (non-percussion,
  MG-753 R30) whose notes of positive duration overlap in time. A note's line is its rank by pitch, highest first,
  among the track's notes sounding at the note's onset (a note sounds at t when onset <= t < onset + duration).
  Equal pitches at one onset are ranked by their order in the track's note list (stable; reading R-890-1). This is the
  V7 sentence as the MG-875 reference reads it (RD-V2-6).
- Q: A line can still hold overlapping notes (a held high note, then a new higher note). How does a line stay a
  monophonic voice? → A: Within a line a note ends where the line's next note begins (MG-875 reading RD-V2-6), so each
  line is one monophonic voice as theory version 1 section 2 requires; the product and the reference read V7 the same
  way.
- Q: Where do the lines go in the voice order? → A: In place of their track, line 1 first (V7: "the lines take the
  track's place in role order, highest first"). With an undeclared order the tracks are first ordered by mean pitch
  as in MG-753 (A3, on the unseparated track), then each separated track is replaced by its lines. With a declared
  order each listed separated track is replaced the same way.
- Q: Which bass and top does a cadence use when an outer voice is a line? → A: The version 1 sections 2 and 11
  readings applied to the separated voices: the bass is the lowest voice's pitch at the span onset (none when that
  line rests there; with the MG-753 R28 onset tolerance unchanged); the top is the highest voice's last note with
  onset in the final span, else its note sounding at tf - 1 when its onset is in the penultimate span (reading
  R-890-2). MG-753's FR-018 polyphonic-track reading (lowest pitch of the lowest track, highest pitch of the highest
  track's last onset) is used only without separation.
- Q: Does the chord labeller read the separated lines? → A: Yes: V7 separates "before any rule runs", so the realised
  harmonic spans are labelled from the separated voices (a note shortened by the line rule counts only until the
  line's next note). No labeller parameter changes (coverage floor, candidates, tie-break).
- Q: Does separation apply to the chord-map report as well? → A: Yes; both reports of one checker run use the same
  voice set and both record the separation (as MG-885 did for its guard). The seam metrics read only the realised
  report.
- Q: What does a report carry? → A: With `sep/1`: `voice_separation: "sep/1"`, `separated_tracks` (composition track
  indexes that were split, ascending), the line names `<track name>.<k>` in `voices`, `polyphonic_tracks` empty and no
  `diagnostic_polyphonic` flag; each finding whose highest or lowest voice is a line adds `separation: "sep/1"` and
  `composition_tracks` (source track index per voice in the finding) to its evidence. Without it (default) none of
  these fields appear.
- Q: Does the quantisation guard read separated notes? → A: No; the guard (V1 or V2) reads the input notes before
  separation, so separation never changes `off_grid_notes`, and `diagnostic_unquantised` keeps precedence.
- Q: Does the seam report change? → A: The seam metrics select `sep/1` and add the field `cadence_voice_separation:
  "sep/1"` to `mg.seam_report/2` (additive, as MG-885 added `cadence_quantisation_guard`); `cadence_theory` stays
  "v1" (the cadence rules stay theory version 1, section 11; only the V7 separation step is taken from version 2).
- Q: Does any CLI get a separation option? → A: No. `studio theory check` and MG-757 exports keep the default; only
  the seam metrics select `sep/1`. A CLI option would be a later id.
- Q: How is the deviation recorded when its code map can only be computed after the code is written? → A: Two steps
  on the implementation branch: first, after the owner's approval and before any code commit, deviation 3 is committed
  (reason, approval, contract wording change with old/new contract hash, E17 reference; no code map, so the frozen
  code check still passes on the unchanged code). Last, the same entry gains its `code` map and
  `fixture_reports_sha256` once the code and tests are final. No other field of the entry changes after the approval
  commit.

### Session 2026-12-06 (/speckit-clarify, autonomous, recommended options taken)

- Q: What shape does `composition_tracks` have on a finding when `sep/1` ran? → A: The same shape MG-753 already uses
  with an undeclared order: [source track index of the highest voice, source track index of the lowest voice]. With
  `sep/1` it is present whenever the highest or lowest voice of the finding is a line (declared or undeclared order),
  else exactly as in MG-753, so findings without a line stay byte-identical (FR-010); the line number is in the voice
  name (`<track>.<k>`).
- Q: What if MG-877 lands first with its own `sep/1` code for the voice-leading checkers? → A: MG-890 reuses that
  helper when its line assignment equals FR-003/FR-004 (checked by the hand-derived line-assignment fixtures of User
  Story 2; the version 2 fixture `pf.crossed_pop` already has monophonic voices, so it cannot check separation); if it
  differs, the difference is reported to the lead as a defect against
  V7/RD-V2-6 and MG-890 does not adopt a different rule (research condition 1).
- Q: What happens if the owner declines seam deviation 3? → A: MG-890 is not implemented; the lead sets it blocked
  with the owner's words, E17 follows the deviation log's 10-song fallback, and removing MG-890 from MG-769's freeze
  preconditions is an owner decision recorded in the next amendment window (FR-021).
- Q: Does the R28 onset tolerance of the realised bass apply to a separated line? → A: Yes, unchanged: the bass reading
  of MG-753 (tolerance PPQ/16) runs on the lowest voice, which with `sep/1` may be a line; no new tolerance.
- Q: Which fixture reports give the deviation's `fixture_reports_sha256`? → A: The hand-built fixture reports of
  `core.r6_seam_metrics` re-run with `sep/1` (its worked example has a Pad track with simultaneous chord notes, so its
  report gains the separation fields); the hash is computed by that test after the code is final and written into
  deviation 3 in the last commit (FR-012).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Chord-track songs return to cadence scope with the separation recorded (Priority: P1)

A researcher runs the realised-notes cadence checker with `sep/1` on a song whose melody and bass are single lines but
whose chord track (keys, guitar, piano, pad or chords) plays overlapping notes. The chord track is split into lines by
V7, so the song is judged on monophonic voices: its scope is `monophonic_tracks` (or `declared_voices`), not
`diagnostic_polyphonic`, and the report says that `sep/1` ran and which tracks it split.

**Why this priority**: without it, 14 of the 24 R6-004 songs (21 of 25 defined cadence boundaries) stay out of the E17
primary, and E17 falls back to n = 10.

**Independent Test**: a hand-built fixture with a monophonic melody, an overlapping chord track and a monophonic bass;
run the checker with `sep/1` and read the scope, `separated_tracks` and the voices.

**Acceptance Scenarios**:

1. **Given** a song with a monophonic melody, a monophonic bass and a chord track whose chords overlap by 120 ticks at
   PPQ 480, **When** the checker runs with `sep/1`, **Then** the realised report's scope is `monophonic_tracks`,
   `diagnostic_polyphonic` is not among the scope flags, `polyphonic_tracks` is empty, `separated_tracks` names the
   chord track, `voice_separation` is `sep/1` and `voices` lists the chord track's lines `<name>.1`, `<name>.2`, ... in
   place of the track.
2. **Given** each of the 24 R6-004 songs (tests/fixtures/r6/main/songs) compiled in default engine mode without
   humanising, **When** the checker runs with `sep/1` and the version 2 quantisation guard, **Then** no song is
   `diagnostic_polyphonic`, and every song research listed as polyphonic (KEYS 01, 02, 19, 21; GUITAR 04, 05, 06;
   PIANO 07, 09; PAD 13, 14, 15; CHORDS 17, 18) has its separated track(s) in `separated_tracks`.
3. **Given** a cadence whose highest voice is a separated line, **When** the finding is written, **Then** its evidence
   has `separation: "sep/1"` and `composition_tracks`, and its top is that line's last onset in the final span.

---

### User Story 2 - Line assignment follows the V7 text exactly (Priority: P1)

A reviewer checks that the separation is the V7 rule and nothing else: each note's line is its pitch rank among the
track's notes sounding at its onset; lines are monophonic; the bass and top of a cadence come from the separated outer
voices.

**Why this priority**: research's condition 1 binds the rule and its parameters to the V7 text; a different reading
would be a new, unapproved measure.

**Independent Test**: micro-fixtures with known line assignments.

**Acceptance Scenarios**:

1. **Given** a track with a held C5 whole note and E4, G4 quarter notes struck at beat 1 and an A5 struck at beat 3,
   **When** it is separated, **Then** C5 is line 1, G4 line 2 and E4 line 3 (ranks at beat 1), A5 is line 1 (rank at
   beat 3), and C5 ends at A5's onset in line 1.
2. **Given** two notes of equal pitch struck together in one track, **When** it is separated, **Then** the first in
   the track's note list is the lower line number (R-890-1).
3. **Given** a lowest track that is separated and whose lowest line rests at a span onset, **When** the cadence is
   read, **Then** the bass is none at that onset (version 1 section 2), handled exactly as MG-753 handles a lowest
   voice that rests at a span onset (bass none; no root position and no chord-tone penultimate bass).
4. **Given** a track whose notes never overlap, **When** the checker runs with `sep/1`, **Then** the track is not
   separated and keeps its name and position.

---

### User Story 3 - Version 1 and monophonic results do not move (Priority: P1)

Existing users of the checker (MG-753 tests, `studio theory check`, MG-757 exports, recorded evidence) keep their
results: without `sep/1` every report is byte-identical, and with `sep/1` a song with no overlapping track has the same
findings and values.

**Why this priority**: MG-753 is recorded (cycle-time rule 8); research's acceptance requires the 10 monophonic songs
unchanged and the dev fixtures byte-identical.

**Independent Test**: the MG-753 test suites with their stored expectations; a byte comparison of default and explicit
none options; a comparison of `sep/1` and none reports on monophonic inputs.

**Acceptance Scenarios**:

1. **Given** any composition, **When** the checker runs with default options, **Then** the report bytes equal those of
   explicit "none" options and carry no separation field.
2. **Given** the MG-753 suites `core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes` and
   `core.r6_theory_chord_labeller`, **When** they run after this change, **Then** they pass unchanged (dev fixtures
   byte-identical).
3. **Given** every MG-753 dev cadence fixture and each of the 10 R6-004 songs with no overlapping voice track, **When**
   the checker runs with `sep/1`, **Then** every finding and not-applicable entry is byte-identical to the default run,
   and the report differs only by `voice_separation: "sep/1"` and an empty `separated_tracks`.

---

### User Story 4 - Seam reports use sep/1 under an owner-approved, recorded deviation 3 (Priority: P1)

The seam metrics (MG-756) run the cadence checker with `sep/1`, so `cadence_scope` follows the E17 scope rule with the
separation recorded. Because the checker, the seam code and the seam contract are frozen, the change is recorded as
seam deviation 3 in `seam-metrics.frozen.json`, chained from deviation 2, with the owner's approval, the research
audit citation, new code-map hashes, a new fixture report hash and an E17 reference; the freeze check accepts the
record and still refuses it when the owner approval is removed.

**Why this priority**: E17 reads the seam reports; a checker-only change would leave every polyphonic song excluded.

**Independent Test**: `governance.r6_seam_contract_frozen` and `core.r6_seam_metrics`.

**Acceptance Scenarios**:

1. **Given** the freeze record with deviation 3, **When** the freeze check runs, **Then** the chain (frozen hash ->
   deviation 1 -> deviation 2 -> deviation 3) is verified, the contract and every code-map file hash match and the
   check passes.
2. **Given** the same record with deviation 3's owner approval replaced, **When** the freeze check evaluates it against
   MG-760's start, **Then** it is refused.
3. **Given** a seam report of any song, **When** it is written, **Then** it carries `cadence_voice_separation: "sep/1"`.
4. **Given** the implementation branch, **When** its history is read, **Then** the commit that adds deviation 3 (with
   `approved_by` naming the owner) precedes every commit that changes a code file of the measure.

### Edge Cases

- A track that overlaps only through zero-duration notes: zero-duration notes are ignored (as in MG-753), so it is not
  separated.
- Three or more simultaneous notes, then fewer: higher line numbers rest where fewer notes sound; a resting line has no
  pitch at that time.
- A note that starts while a same-line note still sounds: the earlier note is shortened to the later onset (line rule).
- A separated track that is the only voice track: its lines are both the highest and the lowest voice.
- A declared voice order that lists a track twice or an index outside the song: handled as MG-753 handles the
  declared order (out-of-range indexes dropped); separation replaces each listed occurrence in place.
- A percussion track with overlapping hits: never a voice track (R30), never separated.
- A song that is both polyphonic and unquantised: with `sep/1` the polyphonic flag disappears; `diagnostic_unquantised`
  still applies by the selected guard.
- Humanised or performed input: out of scope as in MG-753; separation reads whatever notes the composition holds.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The cadence checker options MUST let a caller select the voice separation: none (default) or `sep/1`.
- **FR-002**: With none, every report (both modes) MUST be byte-identical to the report before this feature for every
  input; no new field appears.
- **FR-003**: With `sep/1`, every voice track whose positive-duration notes overlap in time MUST be split into lines by
  V7: a note's line is its pitch rank (highest first, rank 1 = line 1) among the track's notes sounding at the note's
  onset; equal pitches at one onset are ranked by note-list order (R-890-1).
- **FR-004**: Within a line a note MUST end where the line's next note begins (RD-V2-6), so each line is monophonic.
- **FR-005**: The lines MUST take their track's place in the voice order, line 1 first, for both an undeclared
  (mean-pitch, computed on unseparated tracks) and a declared order; lines are named `<track name>.<k>`.
- **FR-006**: The realised and chord-map readings (harmonic-span labelling, bass, top, section 11 table, not-applicable
  reasons) MUST run on the separated voice set with the version 1 sections 2 and 11 definitions unchanged (R-890-2).
- **FR-007**: With `sep/1` a report MUST carry `voice_separation: "sep/1"` and `separated_tracks`; `polyphonic_tracks`
  MUST be empty and `diagnostic_polyphonic` MUST NOT be a scope flag; the scope is `declared_voices` or
  `monophonic_tracks` unless the quantisation guard sets `diagnostic_unquantised`.
- **FR-008**: Every finding whose highest or lowest voice is a separated line MUST record `separation: "sep/1"` and
  `composition_tracks` = [source track of the highest voice, source track of the lowest voice] in its evidence; a
  finding without a line keeps MG-753's evidence exactly (byte-identical, FR-010).
- **FR-021**: If the owner declines seam deviation 3, nothing of MG-890 is implemented; the lead records MG-890 blocked
  with the owner's words and E17 follows the 10-song fallback of the deviation log.
- **FR-009**: The quantisation guard MUST read the input notes before separation; separation never changes
  `off_grid_notes`.
- **FR-010**: With `sep/1`, on an input with no overlapping voice track, every finding and not-applicable entry MUST be
  byte-identical to the default run.
- **FR-011**: The seam metrics MUST run the cadence checker with `sep/1` (beside the MG-885 version 2 guard) and add
  `cadence_voice_separation: "sep/1"` to each seam report; `cadence_theory` stays "v1"; no other seam definition
  changes.
- **FR-012**: The seam contract (`seam-metrics.md`) MUST state the separation (cadence row, cadence theory paragraph,
  consumer rule) and the change MUST be recorded as deviation 3 in `seam-metrics.frozen.json`: `old` = deviation 2's
  `new`, `new` = the edited contract's sha256, `date`, `recorded_utc`, `reason`, `e17_reference` (an existing file
  under docs/lab/, the Paper v2 deviation log), `approved_by` naming the owner with the approval date, and, once the
  code is final, the `code` map of every file of the measure and `fixture_reports_sha256`.
- **FR-013**: Deviation 3 (with `approved_by` filled from the owner's actual approval, never before it) MUST be committed
  before any commit that changes a code file of the measure; the owner approval date is filled in only after the owner
  approves. tasks.md carries an explicit, unticked task "implement only after the owner approves seam deviation 3".
- **FR-014**: The deviation 3 entry's `reason` and `approved_by` MUST cite research's no-peek audit: research/paper
  commit f78d630db (`docs/lab/eng-support/redteam-verification.md`, "Seam deviation 3 (MG-890) no-peek audit") and its
  cut-off (about 2026-12-06T17:50Z) (research condition 4).
- **FR-015**: If deviation 3 would be recorded more than one day after that cut-off (after 2026-12-07T17:50Z), it MUST
  NOT be recorded until research has rescanned the interval and the rescan result is cited in the entry (research
  condition 5).
- **FR-016** (research condition 1): The `sep/1` rule and every parameter of it MUST come only from the theory v2 V7
  text and the R6-004 plans (with the version 1 sections 2 and 11 and the MG-875 reading RD-V2-6 that apply that text);
  no parameter or reading is chosen from observed checker, seam or analysis results.
- **FR-017** (research conditions 2 and 3): Until deviation 3 is recorded, nobody (the feature agent included) runs any
  seam, cadence or key-estimate measure, or any analyze command, on boundary-aware output (MG-760, MG-766) of the R6-004
  songs or on any E17 variant; MG-891 condition 5 (no peek: `--engine-mode boundary-aware` only on hand-built fixtures
  or planted songs) still applies. Default-mode checks on the R6-004 songs are allowed.
- **FR-018**: The freeze check (`governance.r6_seam_contract_frozen`) MUST accept the three-entry chain, MUST keep its
  existing cases, and MUST gain a planted case that deviation 3 with its owner approval replaced fails against MG-760's
  start; its exact deviation count pin moves from 2 to 3.
- **FR-019**: A new test `core.r6_theory_cadence_sep1` MUST cover User Stories 1-3 (fixtures, R6-004 default-mode
  census, byte-identity) and the tests named in the ledger acceptance (`core.r6_theory_cadence_checker`,
  `core.r6_theory_cadence_modes`, `core.r6_theory_cadence_sep1`, `governance.r6_seam_contract_frozen`) MUST pass, with
  `core.r6_seam_metrics` and the full Release suite.
- **FR-020**: The checker stays in the Qt-free core (no Qt, no I/O, no network, 0 USD). MG-877 may add its own `sep/1`
  helper for the voice-leading checkers; whichever lands second MUST reuse one shared helper (same line assignment as
  FR-003/FR-004; a differing MG-877 rule is reported as a defect, never adopted).

### Key Entities

- **Voice separation option**: none or `sep/1`; selected by the caller; recorded in the report when `sep/1`.
- **Line**: one monophonic voice cut from a polyphonic track by `sep/1`; name `<track>.<k>`, source track index,
  position in the voice order.
- **Deviation 3 entry**: the fourth link of the seam freeze chain (frozen hash, deviations 1, 2, 3), with the owner's
  approval and research's audit citation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the 24 R6-004 songs (default mode), 0 songs are `diagnostic_polyphonic` with `sep/1`, and all 14 songs
  research listed as polyphonic name their chord track(s) in `separated_tracks`.
- **SC-002**: On the 10 R6-004 songs with no overlapping voice track, 100% of findings and not-applicable entries are
  byte-identical between the `sep/1` and default runs.
- **SC-003**: 100% of default-option reports are byte-identical to the pre-feature reports; the three MG-753 suites pass
  unchanged.
- **SC-004**: The freeze check passes on the three-entry chain and fails on each planted defect (approval removed,
  broken chain, changed code file without a code map).
- **SC-005**: The branch history shows the deviation 3 commit (owner approval recorded) before the first code change of
  the measure; zero runs of a seam, cadence, key or analyze command on boundary-aware R6-004 or E17-variant output
  before that commit (research's tool-log check).

## Assumptions

- MG-885 (deviation 2, quantisation guard option) merges to main before MG-890's implement starts; deviation 3 chains
  from deviation 2's `new` hash (e4eceb151c429282057c0383a53d8635f60749a3a90ed7b81d7baa2f256e6333 on the MG-885 branch).
  If MG-885's recorded hash differs, deviation 3 uses the hash on main.
- Research writes the E17 deviation-log note for deviation 3 (Paper v2 `deviation-log.md`) on research/paper; the entry
  cites that file, which already exists on main.
- If MG-890 has not passed by the MG-769 evidence freeze, E17 follows the deviation log's 10-song fallback; MG-769
  treats MG-890 as an open freeze precondition (MG-769 spec, D1).
- No CLI option, MCP tool or UI change; no provider, network or spend.
