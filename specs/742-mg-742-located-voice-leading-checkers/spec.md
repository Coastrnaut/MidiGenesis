# Feature Specification: Located voice-leading checkers

**Feature Branch**: `feat/mg-742-voice-leading`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-742 (R6-216) Located voice-leading checkers. Why: theme T29 (Music-theory checker validation); informs paper reasons C15-R1, C15-R4, C03-R1, C03-R3 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: each voice-leading rule the product checks reports where it fires (C15-R4, C03-R3): parallel fifths, parallel octaves and unisons, hidden fifths and octaves in the outer voices, voice crossing, spacing wider than an octave between adjacent upper voices, range against the instrument profile, unresolved leading tone and unresolved chordal seventh, as located findings in the shared mg.theory.finding/1 schema. Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1. Acceptance: every voice.* metric value equals the rate derived from the located findings on the R6-004 songs; development-split fixtures are found at their planted locations; no existing metric value or golden changes. Failure that must be detectable: a voice.* metric disagrees with its located findings."

## Predecessor status (divergence note)

This specification was written in the pipelined spec phase (owner schedule rule 2026-12-05) while its predecessor
MG-728 (reference theory checkers, R6-178) was still in progress. It is based on MG-728's contract
`contracts/reference-cli.md` and spec as of commit `695fa545` (after MG-728's red-team fold-ins: the B5 independence
rule, the input-validation list with exits 5 and 1, the B4 scoring reading and the `no_upper_pair` not-applicable
reason) and its section "Shared exact-multiset scoring rule" at commit `481d4333`; an earlier draft cited `b94d0e26`. MG-728's contract may still change before it closes: the implementer
re-reads that contract (and only the contract and the spec's requirement text, never its reading-decision table)
before `/speckit-implement`, and implementation does not start until MG-728 is reported done. MG-725 (frozen definitions
`docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, sha256
`c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`, finding schema in its section 15) is on main.

## Clarifications

### Session 2026-12-05

- Q: Does this feature change existing metrics? → A: No; the checkers sit beside them and a test proves equal rates (FR-006, FR-008, User Story 2).
- Q: May the product side read the reference checkers? → A: Allowed only as a black box (their outputs on the development split, through the `check` command); the reference code is frozen and is not edited, and its code, reading decisions (RD table) and adjudication notes are never opened (FR-011, User Story 3).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-012).
- Q: Which voice.* metrics must equal a rate derived from located findings? → A: The four whose formula counts instances that can be located, as descriptive rates under the metric reading's own `metric.voice.*` rule ids (red-team M2; not construct validity) (`voice.parallel_perfect_rate`, `voice.crossing_rate`, `voice.spacing_wide_rate`, `voice.unresolved_tendency`); `voice.assignment_cost` (a mean displacement) and `voice.outer_contrary_motion` (a share of contrary motion, not a violation) are not rates of any rule and are only checked unchanged (lead decision, reversible).
- Q: Does this feature add the performed-MIDI preprocessing step that definitions section 16 defers (snapping onsets, bridging short rests before D5)? → A: No; exact ticks are compared as the definitions' input-scope convention states, and the preprocessing step goes to MG-874 (research ruling, research/paper `55902b36`; recorded in plan Known issues). The full handling of performed MIDI and pop texture (MG-725 red-team M10) is set out in "Performed MIDI and pop texture" below: partly specified here (no hidden preprocessing, overlap refusal, version and preprocessing recorded per finding, pop convention marked), partly scoped out with reasons.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each voice-leading rule reports where it fires (Priority: P1)

A person or agent checking a passage (an arrangement in the studio, a song produced through the CLI or MCP tools, or a
constructed fixture in an experiment) needs to know not only that a voice-leading rule fired but exactly where: which
rule, which voices (and tracks), which bar, beat and tick, how severe, and the pitches that triggered it. The product
checker reports each of the eight voice-leading rules of the frozen definitions as located findings in the shared
format `mg.theory.finding/1`: `vl.parallel_fifths`, `vl.parallel_octaves_unisons`, `vl.hidden_outer`,
`vl.voice_crossing`, `vl.spacing_upper`, `vl.range`, `vl.unresolved_leading_tone`, `vl.unresolved_seventh`.

**Why this priority**: a rate without a location cannot be acted on (C15-R4, C03-R3); every later consumer (semantic
merge check MG-745, the theory CLI, experiment E51 = MG-808) needs located findings.

**Independent Test**: `core.r6_theory_voice_checkers` checks every hand-worked voice-leading example of the definitions
(3a-3d and the 3b contrary alternative, 4a-4b, 5a-5b, 6a-6b, 7a-7c, 8a, 9a-9f, 10a-10c), every voice-leading passage of
the committed development split (`tests/r6/theory/fixtures/dev/`), the `vl.*` hard-negative content of the 24 cadence
passages, and the product-side micro-cases of FR-017, scoring by the shared exact-multiset rule (FR-015).

**Acceptance Scenarios**:

1. **Given** a development-split rule passage of a voice-leading rule (for example `pf.step`, planted parallel fifths
   at a stated bar, beat, tick and voice pair), **When** the product checker checks it, **Then**, by the shared
   exact-multiset rule (FR-015), the multiset of its findings of each scored rule equals the label's `expected` entries
   of that rule exactly (nothing missing, nothing extra, duplicates counted), every `expected_absent` rule without an
   `expected` entry has no finding, and the rule-level not-applicable dict `{rule: reason}` equals
   `rules_not_applicable` restricted to `vl.*`.
2. **Given** a development-split hard negative (for example `hn.contrary_fifths`, `hn.fifths_across_rest`,
   `hn.octave_shift_fifth`, `hn.crossing_one_onset`, `hn.spacing_exact_octave`, `hn.range_on_bound`,
   `hn.inner_lt_descends`, `hn.seventh_rising_43`) or a cadence passage, **When** it is checked, **Then** no finding of
   any `vl.*` rule listed in its `expected_absent` is reported.
3. **Given** a worked example of definitions sections 3-10, **When** it is checked, **Then** the multiset of its `vl.*`
   findings equals the label's `expected` exactly: any extra or missing finding fails (so a checker that flags 3d,
   3b-alt, 5b, 6b, 7b, 7c, 9a, 9c, 9d, 9e, 10a or 10c fails). The not-applicable dict is not compared on worked
   examples, whose labels carry none (label content deferred to MG-874).
4. **Given** any reported finding, **When** it is validated against the field table of definitions section 15,
   **Then** every field is present with the stated type, `definitions_sha256` equals the frozen hash, `label_source`
   is `checker`, `tick` equals the bar/beat formula of definitions section 2 for a 4/4, 480-PPQ passage, and the
   evidence holds `reading`, `preprocess`, `scope` and `kind` (FR-014).
5. **Given** a passage with no chord map or no key, **When** the leading-tone and seventh rules are asked to check it,
   **Then** they report no finding and a rule-level not-applicable entry (`no_chord_map` when the chord map is empty,
   else `no_key`); a passage with fewer than three voices gives `vl.spacing_upper` the rule-level entry
   `no_upper_pair`; a boundary touching an unknown chord span or a gap in the chord map gives one location-level entry
   `unknown_chord` per rule and boundary tick.
6. **Given** a voice whose notes overlap (not a monophonic line), **When** the definitions reading is asked to check
   it, **Then** the check is refused with the named diagnostic `theory.voice_not_monophonic` naming the voice, and no
   partial findings are returned.
7. **Given** input outside the definitions' input scope (meter other than 4/4, PPQ other than 480, an onset or end off
   the 40-tick grid, or a rest shorter than 120 ticks inside a voice), **When** it is checked, **Then** every
   timing-dependent rule (all `vl.*` except `vl.range`) reports rule-level not-applicable `input_out_of_scope` with the
   cause, and no finding of those rules (FR-016).
8. **Given** a passage declared `pop`, **When** spacing, crossing or leading-tone findings are reported, **Then** each
   carries `scope: "convention"` and `kind: "observation"` (never a verdict, C2); every other definitions finding
   carries `scope: "sourced"` and `kind: "verdict"`.

---

### User Story 2 - Each voice.* rate metric is traced to located metric findings (Priority: P1)

Someone reading a song's metric report sees `voice.parallel_perfect_rate`, `voice.crossing_rate`,
`voice.spacing_wide_rate` and `voice.unresolved_tendency`. They need each value traced to places in the song: the
metric reading lists the located instances the metric's own version-1 formula counts, under its own rule ids
(`metric.voice.*`, FR-006), and the observation count, so each rate is a descriptive share of located instances. This
is traceability only: it says nothing about whether the metric measures the definitions' rule (construct validity), and
no statement for C15-R1 or C03-R1 may imply that it does.

**Why this priority**: the failure that must be detectable is a voice.* metric disagreeing with its located findings,
or a located finding that is not where it claims to be.

**Independent Test**: `core.r6_theory_voice_consistency` compiles each of the 24 frozen R6-004 songs
(`tests/fixtures/r6/main/songs/`), computes the voice.* metrics with the existing metric code and the metric reading,
and compares counts, locations and coverage.

**Acceptance Scenarios**:

1. **Given** each of the 24 R6-004 songs, **When** the four rate metrics are computed and the metric findings are
   counted, **Then** for every metric the derived rate (findings / observations) equals the metric's raw value exactly
   (same integer counts, so the same double), and the metric is unknown exactly when the observation count is 0.
2. **Given** each metric finding, **When** its witness is re-derived from the song at its tick (the sounding pitches,
   parts or skyline notes its evidence names), **Then** the witness holds; a test-only shift of one finding by one
   tick makes the witness check fail.
3. **Given** a test-only perturbation that removes one finding, adds one observation, or relabels one finding to
   another metric's rule id, **When** the comparison runs on it, **Then** it reports the disagreement (metric id, song,
   both values) and fails.
4. **Given** the 24 songs, **When** the test ends, **Then** it prints per metric the number of songs with a known value
   and the number of findings, and fails unless each of the four metrics has at least one finding over the set and the
   seventh branch (`metric.voice.unresolved_seventh`) is hit at least once.
5. **Given** the two voice.* metrics that are not rates of a rule (`voice.assignment_cost`,
   `voice.outer_contrary_motion`), **When** the consistency test runs, **Then** it lists them as not derived from
   findings and checks only that their values are unchanged.
6. **Given** the six voice.* values of the 24 songs recorded from main before any change (committed baseline),
   **When** they are compared after this feature, **Then** they are equal; every other metric value, unit, version
   and description is guarded by the existing test suites, which stay green (the checker sits beside the metrics).

---

### User Story 3 - Agreement with the independent reference checker, used only as a black box (Priority: P2)

The product checker and the MG-728 reference checker are two implementations of the same frozen definitions. The
product's tests may consult the reference only through its `check` command, as an external oracle, never by reading
its code or its reading-decision notes. Agreement on the development split is a development check only: E51 (MG-808)
counts agreement on the test split only, because the product may be corrected on the development split after seeing
oracle output (FR-011).

**Why this priority**: independence is what makes later disagreement analysis meaningful (research red-team B5); the
labels of User Story 1 already give the primary pass criterion.

**Independent Test**: inside `core.r6_theory_voice_checkers`, for every voice-leading rule passage and worked example of
the development split, the reference `check` command is run on the passage's note list and its `vl.*` findings are
compared with the product's by the shared exact-multiset rule.

**Acceptance Scenarios**:

1. **Given** a development-split passage, **When** the product checker and the reference `check` command both check
   it, **Then** their `vl.*` findings are equal as multisets under the matching key (rule id, subtype, voices, tick)
   and, on rule passages, their rule-level not-applicable dicts `{rule: reason}` are equal.
2. **Given** a disagreement on any passage that is not on the product's own known-label-defects list (FR-004a),
   **When** the test runs, **Then** it fails and names the passage, the rule and both finding lists. Triage is decided
   in advance: the definitions text decides; a product fix is logged with its deciding sentence in the oracle-change
   log (FR-011); a suspected reference defect is a blocker reported to the lead; a case covered by a recorded product
   reading (plan, "Product reading decisions") is reported as reading-dependent and goes to MG-874. Disagreements on
   listed label-defect passages are printed (`oracle_label_defects=<n>`) and do not fail the test.
3. **Given** the reference cannot be run (no Python interpreter configured, or the script missing), **When** the test
   runs, **Then** it prints `oracle=skipped` and FAILS (the pass line requires `oracle=ran`), so a gate can never pass
   without the oracle.
4. **Given** the reference `check` command exits non-zero on a passage (1 internal error, 2 usage, 3 io, 5 validation),
   **When** the test runs, **Then** the passage is reported as an oracle failure with the exit code and stderr, the
   test fails, and the passage is never counted as agreement.

---

### Edge Cases

- A crossed pair (h < 0) is checked with |h|, so parallel fifths across an inverted pair are found (example 3c; no
  crossing finding there, as the pair is inverted at one onset only under the D1 onset-count reading).
- Both voices moving by whole octaves in the same direction (+12, +24, ...) is an octave shift and not a parallel
  (example 3d), in any pair including chorale inner pairs.
- Any rest in either voice between two pair onsets breaks the transition (D5); a rest does not end a crossing run (D1
  onset-count reading, runs over E(i, j), not over a global onset grid) or a spacing run; a unison does end a crossing
  run.
- An appoggiatura at a change of function may produce a leading-tone or seventh finding that is a known false
  positive (C1); such findings carry `possible_appoggiatura: true` when the resolution pitch is not a chord tone of the
  starting span.
- A tendency tone held or prepared from before the ending span is checked by the recorded product reading P-RD1 (plan);
  the text is ambiguous and the ambiguity goes to MG-874.
- Exactly 12 semitones of spacing, and a pitch exactly on a range bound, are not findings.
- A leading tone or seventh whose voice rests within one beat after the change ends the line: no finding; the window
  is closed at tc + 480.
- Several findings at one tick (different pairs or rules) are all reported, in a fixed order.
- A passage with one voice: pair rules check nothing; range still applies.
- Humanised timing, other meters and other PPQ: rule-level `input_out_of_scope` (FR-016); no snapping or rest bridging
  is done by this feature.
- A song track that is polyphonic (overlapping notes) is refused by the definitions reading
  (`theory.voice_not_monophonic`); songs are always checked in the metric reading.
- A song with a key change: each boundary is checked in the key sounding at its tick; a boundary between spans in
  different keys is location-level not-applicable `key_change` (product reason).
- An empty passage gives no findings and, in the metric reading, every rate metric unknown.

### Performed MIDI and pop texture (MG-725 red-team M10, follow-up item 8)

The frozen definitions assume quantised, legato input and one monophonic voice per track (definitions sections 2 and
16). This feature decides each point as follows:

| point | decision in MG-742 | reason |
|---|---|---|
| Quantisation / onset tolerance, meter, PPQ | **Scoped out, with an explicit signal.** No snapping, onset tolerance or rest bridging; out-of-scope timing, meter or PPQ gives rule-level `input_out_of_scope` with its cause (FR-016); every finding records `preprocess: "none"` (FR-014). | Snapping or bridging changes what D5 and the one-beat window mean; definitions section 14 requires a new definitions file and fixture set for a changed reading (MG-874). |
| Overlapping notes within a voice | **Specified.** Refused with `theory.voice_not_monophonic` naming the voice (FR-010); never silently trimmed. | Trimming is preprocessing (row above). |
| Voice separation for non-chorale and pop textures (polyphonic pad tracks) | **Scoped out.** A polyphonic track is refused by the definitions reading; songs are checked in the metric reading, whose findings carry `scope: "metric"` and their own rule ids. | The definitions require a declared, versioned voice-separation step (section 16); it belongs to MG-874 item 2. |
| Pop scope of spacing, crossing and leading-tone findings | **Specified (separate class).** In a passage declared `pop`, every `vl.spacing_upper`, `vl.voice_crossing` (D1 onset-count reading) and `vl.unresolved_leading_tone` finding, on any pair or voice, carries `scope: "convention"` and `kind: "observation"`; never a verdict (C2). The matching key is unchanged, so label and oracle comparisons are unaffected. | Definitions sections 7 and 16 call pop findings a convention; the research ruling on MG-725 M10 forbids pad-voice verdicts before MG-874 item 2. |
| Definitions version per finding | **Specified.** Every finding carries `definitions_sha256` (section 15) and, in its evidence, `reading`, `preprocess`, `scope` and `kind` (FR-007, FR-014). | Lets later preprocessing or separation versions be told apart. |

The follow-up (quantisation and voice separation as declared, versioned steps with their own definitions file and
fixtures) belongs to MG-874 (research ruling on MG-725's deferred majors, research/paper `55902b36`,
docs/lab/eng-support/redteam-verification.md); this table is the explicit scope-out the ruling asks for.

### Constraints and limitations (research ruling, binding)

- **C1 (M5, limitation)**: an appoggiatura (a non-chord tone struck on the change of function at tc and resolving
  later) is a known false-positive class of `vl.unresolved_leading_tone` and `vl.unresolved_seventh`. Such findings are
  reported as the definitions state, flagged `possible_appoggiatura: true` when the resolution pitch is not a chord tone
  of the starting span; reports and consumers treat them as a known false-positive class until MG-874 lands.
- **C2 (M10, constraint)**: spacing, crossing and leading-tone findings MUST NOT be applied to polyphonic pad tracks or
  pad voices as product verdicts before MG-874 item 2 (voice separation). A polyphonic track is refused by the
  definitions reading; pop findings of these rules are observations (`scope: "convention"`); metric findings are
  `scope: "metric"`. Consumers (MG-745, the theory CLI) MUST drop or segregate both classes and never present them as
  verdicts.
- **C3 (M4, constraint)**: every statement about voice crossing in this feature (spec, plan, reports, finding
  evidence) names the D1 onset-count reading: a crossing is a run of at least 2 consecutive inverted onsets of the pair
  (definitions section 6); a time-based persistence reading is not implemented. Crossing evidence carries
  `reading_d1: "onset_count"`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST provide one checker in the Qt-free core, with no file, network or provider access, that
  reports located findings for the eight voice-leading rule ids of the frozen definitions (section 15).
- **FR-002**: Every definitions finding MUST carry the fields of definitions section 15 (`schema`, `rule_id`,
  `subtype`, `definitions_sha256`, `tracks`, `voices`, `bar`, `beat`, `tick`, `severity`, `evidence`, `label_source`),
  with `label_source: "checker"` and the per-rule severity and evidence fields stated in definitions sections 3-10.
  `tracks` holds voice indexes in role order for a note list and composition track indexes for a song; duplicate
  voice names in a song are made unique as `<name>#<track>`. Bar and beat count from 1.
- **FR-003**: The definitions reading MUST apply definitions sections 2-10 exactly (pair onsets and transitions with D5,
  interval classes by |h|, the octave-shift exception, D1 crossing runs of length >= 2 (onset-count reading, C3) over
  E(i, j), spacing only for adjacent pairs without the lowest voice, inclusive range bounds, the leading-tone and
  seventh procedures with their closed one-beat window [tc, tc + 480], line-ends reading and exceptions (the
  inner-voice exception never for the bass), span merging and the bass at span onset), with voices in the role order
  the passage declares (never recomputed per onset). A note list's role order is its array order, and each voice's
  `rank` must equal its position (else `theory.notes_invalid`). Where the text is ambiguous, the product follows a
  recorded product reading decision (plan, "Product reading decisions"), never an unrecorded one.
- **FR-004**: The leading-tone and seventh rules MUST take the key and the chord map as inputs and report rule-level
  not-applicable `no_chord_map` (chord map empty; it takes precedence) or `no_key` (key absent), and location-level
  not-applicable `unknown_chord` (one entry per rule and boundary tick touching an unknown span or a chord-map gap), as
  definitions section 2 and the MG-728 contract describe; every finding of these rules reports the key used.
  `vl.spacing_upper` MUST report rule-level `no_upper_pair` when the passage has fewer than three voices. Rule-level
  entries form a dict `{rule: reason}`.
- **FR-004a**: When a development-split label contradicts the frozen definitions, the product test MUST NOT bend the
  checker to the label: the passage goes to a product-side known-label-defects list in the test (passage id and the
  deciding definitions sentence, written from the definitions alone, never copied from MG-728's adjudication), is
  reported to the lead, and is the only allowed mismatch.
- **FR-005**: The range rule MUST compare each note with its voice's profile: the passage's declared range for a
  fixture, and for a song track the instrument profile the product already resolves for that track (role and program),
  using the same bounds the existing instrument check uses; notes are identified uniquely while checking.
- **FR-006**: The metric reading MUST report, for each song, located findings under its own rule ids
  (`metric.voice.parallel_fifths`, `metric.voice.parallel_octaves_unisons`, `metric.voice.crossing`,
  `metric.voice.spacing_wide`, `metric.voice.unresolved_leading_tone`, `metric.voice.unresolved_seventh`) in the schema
  `mg.theory.metric_finding/1`, never under a `vl.*` id, plus the observation counts that the version-1 formulas of
  `voice.parallel_perfect_rate`, `voice.crossing_rate`, `voice.spacing_wide_rate` and `voice.unresolved_tendency`
  count, such that findings / observations equals each metric's raw value exactly and zero observations corresponds to
  the metric being unknown. The derived rate is a descriptive share of located instances, not evidence of construct
  validity. Each metric finding carries a witness (tick and the pitches, parts or skyline notes counted) that can be
  re-derived from the song.
- **FR-007**: Each finding MUST state which reading produced it (`definitions` or `metric.voice/1`) in its evidence;
  the two readings never share a rule id and are never mixed in one report.
- **FR-008**: The feature MUST NOT change any existing metric value, metric description, metric version or golden file.
- **FR-009**: Output MUST be deterministic: the same input gives byte-identical findings in a fixed order (tick, then
  rule id, then voices, then subtype).
- **FR-010**: The definitions reading MUST refuse an input whose declared voice is not monophonic with the named
  diagnostic `theory.voice_not_monophonic` (naming the voice) and return no partial findings. A plain note list is
  validated with the same field list the MG-728 contract names for exit 5 (schema, ppq 480, meter 4/4, voices present,
  typed fields, tick >= 0, dur > 0, pitch 0..127, sorted non-overlapping notes, unique voice names, low <= high,
  sorted non-overlapping chord spans, phrase ends on span onsets, mode major or minor) plus rank == position, and
  refused with `theory.notes_invalid` naming the field. Refusals are library diagnostics; this feature adds no exit
  code (a later CLI maps them to the R6-061 validation exit).
- **FR-011**: Independence (research red-team B5, binding): the product checker and its tests MUST NOT be written from,
  and its author MUST NOT open, `scripts/experiments/theory_reference/**` (`tests/r6/theory/reference/**` before the MG-728 move), MG-728's reading-decision table, its protocol's
  reading-decisions and adjudication sections or the `blind-v1` copy under its spec directory; of MG-728 only
  `contracts/reference-cli.md` and its FR text are read. The reference is consulted only through its `check` command as
  an external oracle in tests. Every product change prompted by an oracle disagreement is logged with the passage and
  the deciding definitions sentence in `specs/742-mg-742-located-voice-leading-checkers/oracle-changes.md`. The source
  scan for the reference path is a proxy, not proof, of independence; the procedural record above is the evidence.
- **FR-012**: The feature MUST make zero outbound connections, cost 0 USD and use no provider.
- **FR-013**: Findings, reports and evidence MUST hold only musical data (pitches, ticks, voice and track names,
  chord labels), hashes and test counts; no credentials, file-system paths of the user, or personal data.
- **FR-014**: Every finding's evidence MUST record `reading`, `preprocess` (`"none"` in this feature), `scope`
  (`"sourced"`, `"convention"` or `"metric"`) and `kind` (`"verdict"` for sourced findings, `"observation"` for
  convention and metric findings), as the table "Performed MIDI and pop texture" states; no snapping, onset tolerance,
  rest bridging, note trimming or voice separation is applied silently.
- **FR-015**: Scoring against labels and against the oracle MUST use the shared exact-multiset scoring rule of the
  MG-728 contract (`contracts/reference-cli.md`, section "Shared exact-multiset scoring rule", commit `481d4333`): per
  scored rule the findings multiset equals the `expected` entries exactly; a worked example passes only when the `vl.*`
  findings multiset equals `expected` exactly; `expected_absent` rules without `expected` entries have no finding.
- **FR-016**: Input outside the definitions' input scope MUST give rule-level not-applicable `input_out_of_scope`
  (with the cause `meter`, `ppq`, `off_grid` or `short_gap`) for every timing-dependent rule (all `vl.*` except
  `vl.range`) instead of findings: a meter other than 4/4 anywhere, PPQ other than 480, an onset or end not on the
  40-tick grid (the common grid of sixteenths and triplet eighths at PPQ 480), or a rest shorter than 120 ticks between
  two notes of a voice (an articulation gap).
- **FR-017**: The song adapter MUST (a) declare the role order once by pitch register (pitched tracks by median pitch,
  highest first; ties by track index; drums excluded) unless the caller gives an explicit track order, which may be a
  subset (only those tracks; an unknown index is `theory.notes_invalid`); (b) derive each chord span's roman from the
  chord symbol's root and pitch classes relative to the key sounding at the span onset, by a declared quality table
  (major, minor and diminished triads; dominant, minor, diminished and half-diminished sevenths) into the definitions
  vocabulary, else `unknown`; (c) use the key sounding at each tick, including key changes, mark a boundary between
  spans in different keys `key_change` (location level), and give `no_key` when the composition's key is only the
  default (not declared) or not major or minor. Product-side micro-cases cover the clauses the fixtures do not: closed
  window at tc + 480, bass at span onset with merged spans (V7 root position to V4/3), span merge V|V|I, chord-map gap,
  crossing runs over E(i, j), inner-voice exception not for the bass, octave shift in a chorale inner pair and +12/+24,
  `no_chord_map` over `no_key` precedence, and the P-RD1 held and prepared tendency tones.
- **FR-018**: No rate is derived from definitions findings (their denominators are undefined); rates exist only in the
  metric reading.

### Key Entities

- **Voiced passage**: voices in role order (name, track index, notes, range profile), optional texture (`two_voice`,
  `chorale`, `pop`, `song`, other), key per tick (with key changes), optional chord map (spans with roman, root, pitch
  classes, seventh pitch class), optional phrase ends, PPQ and meter; built from a plain note list `mg.theory.notes/1`
  or from a song.
- **Definitions finding**: one `mg.theory.finding/1` object (definitions section 15) with a `vl.*` rule id.
- **Metric finding**: one `mg.theory.metric_finding/1` object with a `metric.voice.*` rule id, `scope: "metric"` and
  a witness.
- **Not-applicable entry**: rule id, tick or none, reason (`no_chord_map`, `no_key`, `no_upper_pair`, `unknown_chord`,
  `input_out_of_scope` with cause, `key_change`).
- **Metric observation count**: per rate metric of the metric reading, the number of observations the formula counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the development split's `vl.*` rule passages, 100% score by the shared exact-multiset rule (FR-015),
  and 0 `vl.*` findings are reported on the `expected_absent` rules of hard negatives and cadence passages; the only
  allowed mismatches are passages on the product-side known-label-defects list (FR-004a), each reported to the lead.
- **SC-002**: 100% of the worked examples of definitions sections 3-10 have a `vl.*` findings multiset equal to
  `expected` exactly, and 100% of the product-side micro-cases (FR-017) give their stated result.
- **SC-003**: On all 24 R6-004 songs, 4 of 4 rate metrics equal the rate derived from the metric findings (96 of 96
  comparisons); 100% of metric findings pass the witness check; each metric has at least one finding and the seventh
  branch at least one hit; 100% of perturbations (including the one-tick shift) are detected.
- **SC-004**: 0 changed metric values or golden files across the existing test suites.
- **SC-005**: Product and reference agree on 100% of the development-split voice-leading passages outside the
  product's known-label-defects list, with 0 oracle failures and `oracle=ran` (a skipped oracle fails); this is a
  development check, never an E51 result.
- **SC-006**: `ctest --preset windows-msvc-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"`
  lists exactly 2 tests and both pass; evidence (command, exit code, log sha256, revision, the `oracle=ran` line) is
  written under `.autonomy/evidence/MG-742/`.

## Assumptions

- The frozen definitions (sha256 `c89e75d8...`) are the only rule source for `vl.*` findings; the metric reading
  reproduces the voice.* formulas under its own rule ids and is not a definitions reading.
- The R6-004 songs are the 24 MGL songs under `tests/fixtures/r6/main/songs/`, compiled with the frozen seed 20261203;
  they write harmony as chord symbols (no romans), so the song adapter derives romans (FR-017).
- The development split is the committed MG-725 set under `tests/r6/theory/fixtures/dev/`; its "voice-leading
  passages" are the rule passages (`kind: rule`) of the eight `vl.*` rules and the worked examples (`kind:
  worked_example`) of definitions sections 3-10; the 24 cadence passages are used only for their `vl.*`
  `expected_absent` content (cadence and key scoring belong to MG-753 and MG-736).
- The product author does not read the MG-725 generator's detector either, so the product checker is a third
  implementation written from the definitions.
- Exposure through a studio, CLI or MCP command is left to the theory CLI feature and MG-745; this feature provides the
  core checker and its tests.
- Deferred, each with its owner: worked-example label content (`expected_absent`, not-applicable entries) and the
  held/prepared tendency-tone ambiguity to MG-874; the reference-side bar on reading `checkers_voice.cpp` and versioned
  reference fixes to MG-728; test-split-only agreement counting to MG-808 (E51).
