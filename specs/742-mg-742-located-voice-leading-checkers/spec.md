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
reason); an earlier draft cited `b94d0e26`. MG-728's contract may still change before it closes: the implementer
re-reads that contract (and only the contract and the spec's requirement text, never its reading-decision table)
before `/speckit-implement`, and implementation does not start until MG-728 is reported done. MG-725 (frozen definitions
`docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, sha256
`c89e75d8ad9bfc4b3fac3832c6d2a9055f0bce514c21495b20d8357051a6a9a8`, finding schema in its section 15) is on main.

## Clarifications

### Session 2026-12-05

- Q: Does this feature change existing metrics? → A: No; the checkers sit beside them and a test proves equal rates (FR-006, FR-008, User Story 2).
- Q: May the product side read the reference checkers? → A: Allowed only as a black box (their outputs on the development split, through the `check` command); the reference code is frozen and is not edited, and its code, reading decisions (RD table) and adjudication notes are never opened (FR-011, User Story 3).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-012).
- Q: Which voice.* metrics must equal a rate derived from located findings? → A: The four that are rates of a rule this feature checks (`voice.parallel_perfect_rate`, `voice.crossing_rate`, `voice.spacing_wide_rate`, `voice.unresolved_tendency`); `voice.assignment_cost` (a mean displacement) and `voice.outer_contrary_motion` (a share of contrary motion, not a violation) are not rates of any rule and are only checked unchanged (lead decision, reversible).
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
merge check MG-745, the theory CLI, experiment E51) needs located findings.

**Independent Test**: `core.r6_theory_voice_checkers` checks every hand-worked voice-leading example of the definitions
(3a-3d and the 3b contrary alternative, 4a-4b, 5a-5b, 6a-6b, 7a-7c, 8a, 9a-9f, 10a-10c) and every voice-leading
passage of the committed development split (`tests/r6/theory/fixtures/dev/`), and compares the findings with the
construction labels.

**Acceptance Scenarios**:

1. **Given** a development-split positive passage of a voice-leading rule (for example `pf.step`, planted parallel
   fifths at a stated bar, beat, tick and voice pair), **When** the product checker checks it, **Then** it reports
   exactly the planted finding (rule id, subtype, voices and tick equal to the label) and no finding of any rule in
   the label's `expected_absent` list (a rule present in `expected` is scored by `expected` only; `expected_absent`
   applies to the other rules, as the MG-728 contract's scoring reading states).
2. **Given** a development-split hard negative (for example `hn.contrary_fifths`, `hn.fifths_across_rest`,
   `hn.octave_shift_fifth`, `hn.crossing_one_onset`, `hn.spacing_exact_octave`, `hn.range_on_bound`,
   `hn.inner_lt_descends`, `hn.seventh_rising_43`), **When** it is checked, **Then** no voice-leading finding is
   reported.
3. **Given** a hand-worked example of the definitions with a stated result, **When** it is checked, **Then** the
   findings equal the stated findings (example 3c crossed pair found at bar 1 beat 3; example 9b soprano leading tone
   found at bar 1 beat 1; example 3d, 6b, 9c, 10c no finding).
4. **Given** any reported finding, **When** it is validated against the field table of definitions section 15,
   **Then** every field is present with the stated type, `definitions_sha256` equals the frozen hash, `label_source`
   is `checker`, and `tick` equals the bar/beat formula of definitions section 2 for a 4/4, 480-PPQ passage.
5. **Given** a passage with no chord map or no key, **When** the leading-tone and seventh rules are asked to check it,
   **Then** they report no finding and a rule-level not-applicable entry with reason `no_chord_map` or `no_key`; a
   passage with fewer than three voices gives `vl.spacing_upper` the rule-level entry `no_upper_pair`; and a boundary
   touching an unknown chord span gives a location-level not-applicable entry `unknown_chord`.
6. **Given** a voice whose notes overlap (not a monophonic line), **When** the definitions reading is asked to check
   it, **Then** the check is refused with the named diagnostic `theory.voice_not_monophonic` naming the voice, and no
   partial findings are returned.

---

### User Story 2 - Each voice.* rate metric equals the rate derived from its located findings (Priority: P1)

Someone reading a song's metric report sees `voice.parallel_perfect_rate`, `voice.crossing_rate`,
`voice.spacing_wide_rate` and `voice.unresolved_tendency`. They need to trust that each value is exactly the share of
located findings over the observations the metric counts, so the number can be traced back to places in the song. The
checker therefore offers the metric reading: the located findings and observation counts under the metric's own
version-1 formula, from which each rate is derived as findings divided by observations.

**Why this priority**: the failure that must be detectable is a voice.* metric disagreeing with its located findings
(C15-R1, C03-R1).

**Independent Test**: `core.r6_theory_voice_consistency` compiles each of the 24 frozen R6-004 songs
(`tests/fixtures/r6/main/songs/`), computes the voice.* metrics with the existing metric code and the located findings
of the metric reading, and compares.

**Acceptance Scenarios**:

1. **Given** each of the 24 R6-004 songs, **When** the four rate metrics are computed and the located findings of the
   metric reading are counted, **Then** for every metric the derived rate (findings / observations) equals the metric's
   raw value exactly (same integer counts, so the same double), and the metric is unknown exactly when the observation
   count is 0.
2. **Given** a test-only perturbation that removes one located finding, adds one observation, or relabels one
   finding to a rule of another metric, **When** the
   consistency comparison runs on it, **Then** it reports the disagreement (metric id, song, both values) and fails, so
   a disagreement cannot pass silently.
3. **Given** the two voice.* metrics that are not rates of a rule (`voice.assignment_cost`,
   `voice.outer_contrary_motion`), **When** the consistency test runs, **Then** it lists them as not derived from
   findings and checks only that their values are unchanged.
4. **Given** the six voice.* values of the 24 songs recorded from main before any change (committed baseline),
   **When** they are compared after this feature, **Then** they are equal; every other metric value, unit, version
   and description is guarded by the existing test suites, which stay green (the checker sits beside the metrics).

---

### User Story 3 - Agreement with the independent reference checker, used only as a black box (Priority: P2)

An experiment runner (E51) needs the product checker and the MG-728 reference checker to be two independent
implementations of the same frozen definitions. The product's tests may consult the reference only through its
`check` command, as an external oracle, never by reading its code or its reading-decision notes.

**Why this priority**: independence is what makes later disagreement analysis meaningful (research red-team B5); the
labels of User Story 1 already give the primary pass criterion.

**Independent Test**: inside `core.r6_theory_voice_checkers`, for every voice-leading rule passage and worked example of
the development split, the reference `check` command is run on the passage's note list and its voice-leading findings
are compared with the product's by the matching key of definitions section 15.

**Acceptance Scenarios**:

1. **Given** a development-split passage, **When** the product checker and the reference `check` command both check
   it, **Then** their voice-leading findings are equal as multisets under the matching key (rule id, subtype, voices,
   tick) and their rule-level not-applicable dicts `{rule: reason}` are equal.
2. **Given** a disagreement on any passage that is not on the product's own known-label-defects list (FR-004a),
   **When** the test runs, **Then** it fails and names the passage, the rule and both finding lists; a suspected
   reference defect is reported to the lead as a blocker (the product is never changed to match the reference against
   the definitions text). Disagreements on listed label-defect passages are printed (`oracle_label_defects=<n>`) and do
   not fail the test.
3. **Given** the reference cannot be run (no Python interpreter configured for the build), **When** the test runs,
   **Then** it still checks the labels and prints `oracle=skipped` in its result line (never a silent skip); with an
   interpreter it prints `oracle=ran` and the number of passages compared.
4. **Given** the reference `check` command exits non-zero on a passage (1 internal error, 2 usage, 3 io, 5 validation),
   **When** the test runs, **Then** the passage is reported as an oracle failure with the exit code and stderr, the
   test fails, and the passage is never counted as agreement.

---

### Edge Cases

- A crossed pair (h < 0) is checked with |h|, so parallel fifths across an inverted pair are found (example 3c; no
  crossing finding there, as the pair is inverted at one onset only under the D1 onset-count reading).
- Both voices moving by whole octaves is an octave shift and not a parallel (example 3d).
- Any rest in either voice between two pair onsets breaks the transition (D5); a rest does not end a crossing run (D1
  onset-count reading) or a spacing run; a unison does end a crossing run.
- An appoggiatura at a change of function may produce a leading-tone or seventh finding that is a known false
  positive (C1).
- Exactly 12 semitones of spacing, and a pitch exactly on a range bound, are not findings.
- A leading tone or seventh whose voice rests within one beat after the change ends the line: no finding.
- Several findings at one tick (different pairs or rules) are all reported, in a fixed order.
- A passage with one voice: pair rules check nothing; range still applies.
- Songs in other meters: bar and beat follow the song's meter map; tick is always the primary location.
- Performed (unquantised) MIDI: exact ticks are compared; no snapping or rest bridging is done by this feature
  (see Clarifications).
- A song track that is polyphonic (overlapping notes) is refused by the definitions reading
  (`theory.voice_not_monophonic`); songs are always checked in the metric reading.
- An empty passage gives no findings and, in the metric reading, every rate metric unknown.

### Performed MIDI and pop texture (MG-725 red-team M10, follow-up item 8)

The frozen definitions assume quantised, legato input and one monophonic voice per track (definitions sections 2 and
16). This feature decides each point as follows:

| point | decision in MG-742 | reason |
|---|---|---|
| Quantisation / onset tolerance | **Scoped out.** The definitions reading compares exact ticks and applies no snapping, onset tolerance or rest bridging; every finding records `preprocess: "none"` (FR-014). | Snapping or bridging changes what D5 and the one-beat window mean; definitions section 14 requires a new definitions file and fixture set for a changed reading, which is a new MG id, not a hidden step in this checker. |
| Overlapping notes within a voice | **Specified.** Refused with `theory.voice_not_monophonic` naming the voice (FR-010); never silently trimmed. | Trimming is preprocessing (row above). |
| Voice separation for non-chorale and pop textures (polyphonic pad tracks) | **Scoped out.** A polyphonic track is refused by the definitions reading; songs are checked in the metric reading, which already defines its own voices (register ranks, part medians, skylines). | The definitions require a declared, versioned voice-separation step (section 16); designing and validating one needs its own fixtures. |
| Pop scope of spacing, crossing and leading-tone findings | **Specified (separate class).** When the passage declares texture `pop`, `vl.spacing_upper` and `vl.voice_crossing` findings (crossing under the D1 onset-count reading) on a pair that includes the melody voice, and `vl.unresolved_leading_tone` findings in a pad voice, are reported in the separate class `scope: "convention"` (others `scope: "sourced"`); they are never product verdicts (constraint C2). The matching key is unchanged, so label and oracle comparisons are unaffected. | Definitions sections 7 and 16 call pop findings a convention; the research ruling on M10 requires a separate class until MG-874 item 2. |
| Definitions version per finding | **Specified.** Every finding carries `definitions_sha256` (section 15) and, in its evidence, `reading` and `preprocess` (FR-007, FR-014). | Lets later preprocessing or separation versions be told apart. |

The follow-up (quantisation and voice separation as declared, versioned steps with their own definitions file and
fixtures) belongs to MG-874 (research ruling on MG-725's deferred majors, research/paper `55902b36`,
docs/lab/eng-support/redteam-verification.md); this table is the explicit scope-out the ruling asks for and supersedes
the earlier performed-MIDI note.

### Constraints and limitations (research ruling, binding)

- **C1 (M5, limitation)**: an appoggiatura (a non-chord tone struck on the change of function at tc and resolving
  later) is a known false-positive class of `vl.unresolved_leading_tone` and `vl.unresolved_seventh`: the first
  different pitch within the one-beat window may be the appoggiatura's resolution rather than the tendency tone's.
  Such findings are reported as the definitions state; reports and consumers treat them as a known false-positive
  class until MG-874 lands.
- **C2 (M10, constraint)**: spacing, crossing and leading-tone findings MUST NOT be applied to polyphonic pad tracks as
  product verdicts before MG-874 item 2 (voice separation). In this feature a polyphonic track is refused by the
  definitions reading (`theory.voice_not_monophonic`), and pop findings are kept in the separate class
  `scope: "convention"` (table above). Consumers (MG-745, the theory CLI) MUST NOT present that class as a verdict.
- **C3 (M4, constraint)**: every statement about voice crossing in this feature (spec, plan, reports, finding
  evidence) names the D1 onset-count reading: a crossing is a run of at least 2 consecutive inverted onsets of the pair
  (definitions section 6); a time-based persistence reading is not implemented. Crossing evidence carries
  `reading_d1: "onset_count"`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST provide one checker in the Qt-free core, with no file, network or provider access, that
  reports located findings for the eight voice-leading rule ids of the frozen definitions (section 15).
- **FR-002**: Every finding MUST carry the fields of definitions section 15 (`schema`, `rule_id`, `subtype`,
  `definitions_sha256`, `tracks`, `voices`, `bar`, `beat`, `tick`, `severity`, `evidence`, `label_source`), with
  `label_source: "checker"` and the per-rule severity and evidence fields stated in definitions sections 3-10.
- **FR-003**: The definitions reading MUST apply definitions sections 2-10 exactly (pair onsets and transitions with D5,
  interval classes by |h|, the octave-shift exception, D1 crossing runs of length >= 2 (onset-count reading, C3), spacing only for adjacent pairs
  without the lowest voice, inclusive range bounds, the leading-tone and seventh procedures with their one-beat window,
  line-ends reading and exceptions), with voices in the role order the input declares (never recomputed from pitch).
- **FR-004**: The leading-tone and seventh rules MUST take the key and the chord map as inputs and report rule-level
  not-applicable `no_chord_map` (chord map empty) or `no_key` (key absent), and location-level not-applicable
  `unknown_chord` (a boundary touching an unknown span), as definitions section 2 and the MG-728 contract describe;
  every finding of these rules reports the key used. `vl.spacing_upper` MUST report rule-level `no_upper_pair` when the
  passage has fewer than three voices. Rule-level entries form a dict `{rule: reason}`.
- **FR-004a**: When a development-split label contradicts the frozen definitions, the product test MUST NOT bend the
  checker to the label: the passage goes to a product-side known-label-defects list in the test (passage id and the
  deciding definitions sentence, written from the definitions alone, never copied from MG-728's adjudication), is
  reported to the lead, and is the only allowed mismatch.
- **FR-005**: The range rule MUST compare each note with its voice's profile: the passage's declared range for a
  fixture, and for a song track the instrument profile the product already resolves for that track (role and program),
  using the same bounds the existing instrument check uses.
- **FR-006**: The metric reading MUST report, for each song, the located findings and the observation counts that the
  version-1 formulas of `voice.parallel_perfect_rate`, `voice.crossing_rate`, `voice.spacing_wide_rate` and
  `voice.unresolved_tendency` count, such that findings / observations equals each metric's raw value exactly and zero
  observations corresponds to the metric being unknown.
- **FR-007**: Each finding MUST state which reading produced it (`definitions` or `metric.voice/1`) in its evidence, so
  the two are never mixed in one report.
- **FR-008**: The feature MUST NOT change any existing metric value, metric description, metric version or golden file.
- **FR-009**: Output MUST be deterministic: the same input gives byte-identical findings in a fixed order (tick, then
  rule id, then voices, then subtype).
- **FR-010**: The definitions reading MUST refuse an input whose declared voice is not monophonic with the named
  diagnostic `theory.voice_not_monophonic` (naming the voice) and return no partial findings. A plain note list is
  validated with the same field list the MG-728 contract names for exit 5 (schema, ppq 480, meter 4/4, voices present,
  typed fields, tick >= 0, dur > 0, pitch 0..127, sorted non-overlapping notes, unique voice names, low <= high,
  sorted non-overlapping chord spans, phrase ends on span onsets, mode major or minor) and refused with
  `theory.notes_invalid` naming the field. Refusals are library diagnostics; this feature adds no exit code (a later CLI
  maps them to the R6-061 validation exit).
- **FR-011**: Independence (research red-team B5, binding): the product checker and its tests MUST NOT be written from,
  and its author MUST NOT open, `tests/r6/theory/reference/**` or MG-728's reading-decision notes; the reference is
  consulted only through its `check` command as an external oracle in tests. The product checker is written from the
  frozen definitions and the existing product code only. MG-728's reading-decision table, its protocol's
  reading-decisions and adjudication sections and the `blind-v1` copy under its spec directory are also never opened.
- **FR-012**: The feature MUST make zero outbound connections, cost 0 USD and use no provider.
- **FR-014**: Every finding's evidence MUST record `preprocess` (`"none"` in this feature) and, for findings of a
  passage declared `pop`, `scope` (`"convention"` or `"sourced"`) as the table "Performed MIDI and pop texture" states;
  no snapping, onset tolerance, rest bridging, note trimming or voice separation is applied silently.
- **FR-013**: Findings, reports and evidence MUST hold only musical data (pitches, ticks, voice and track names,
  chord labels), hashes and test counts; no credentials, file-system paths of the user, or personal data.

### Key Entities

- **Voiced passage**: voices in role order (name, track index, notes, range profile), optional texture (`two_voice`,
  `chorale`, `pop`, other), optional key, optional chord map
  (spans with roman, root, pitch classes, seventh pitch class), optional phrase ends; built from a plain note list
  `mg.theory.notes/1` or from a song.
- **Located finding**: one `mg.theory.finding/1` object (definitions section 15).
- **Not-applicable entry**: rule id, tick or none, reason (`no_chord_map`, `no_key`, `no_upper_pair`, `unknown_chord`).
- **Metric observation count**: per rate metric of the metric reading, the number of observations the formula counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the voice-leading positive passages of the development split are found at their planted
  location (rule, subtype, voices and tick), and 0 voice-leading findings are reported on its voice-leading hard
  negatives; the only allowed mismatches are passages on the product-side known-label-defects list (FR-004a), each
  reported to the lead.
- **SC-002**: 100% of the hand-worked voice-leading examples of the definitions give their stated result.
- **SC-003**: On all 24 R6-004 songs, 4 of 4 rate metrics equal the rate derived from the located findings (96 of 96
  comparisons), and a planted disagreement is reported in 100% of the perturbation cases.
- **SC-004**: 0 changed metric values or golden files across the existing test suites.
- **SC-005**: When the reference oracle runs, product and reference agree on 100% of the development-split
  voice-leading passages outside the product's known-label-defects list, with 0 oracle failures (non-zero exits).
- **SC-006**: `ctest --preset windows-msvc-release -R "^(core\.r6_theory_voice_checkers|core\.r6_theory_voice_consistency)"`
  lists exactly 2 tests and both pass; evidence (command, exit code, log sha256, revision) is written under
  `.autonomy/evidence/MG-742/`.

## Assumptions

- The frozen definitions (sha256 `c89e75d8...`) are the only rule source; where the existing voice.* metric formulas
  differ from them (sonority stream, register-rank pairs, part medians, skyline lines), the metric reading reproduces
  the metric and the definitions reading follows the definitions; the two are reported separately.
- The R6-004 songs are the 24 MGL songs under `tests/fixtures/r6/main/songs/`, compiled with the frozen seed 20261203.
- The development split is the committed MG-725 set under `tests/r6/theory/fixtures/dev/`; its "voice-leading
  passages" are the rule passages (`kind: rule`) of the eight `vl.*` rules and the worked examples (`kind:
  worked_example`) of definitions sections 3-10; only these are in scope (cadence and key passages belong to MG-753 and MG-736).
- The product author does not read the MG-725 generator's detector either, so the product checker is a third
  implementation written from the definitions.
- Exposure through a studio, CLI or MCP command is left to the theory CLI feature and MG-745; this feature provides the
  core checker and its tests.
