# Feature Specification: Located harmony and cadence checkers

**Feature Branch**: `feat/mg-753-cadence`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-753 (R6-217), preamble S1. Located harmony and cadence checkers."

**Ledger**: MG-753 (Round 6 research id R6-217, theme T29 music-theory checker validation; informs paper reasons C02-R3,
C17-R3, C15-R4 without moving any claim reason). Kind: build. Cost: offline, 0 USD.

**Dependencies (plan entry)**: MG-736 (R6-177 key-estimate module, `notes_only` key), MG-742 (R6-216 located
voice-leading checkers), MG-651 (R6-249), MG-652 (R6-250).

**Divergence note (pipelined spec phase, 2026-12-05)**:

- Dependency edit queued for the amendment window (owner-approved schedule rule 2026-12-05): MG-753 runs beside
  MG-742 instead of after it, because the shared located-finding schema it needs (`mg.theory.finding/1`) is already
  frozen by MG-725 (merged on main, docs/lab/engineering/rounds/round6/contracts/theory-definitions.md section 15).
  The queued edit drops MG-742 from the dependency list and adds MG-725. MG-753 shares no file with MG-742: it has its
  own header and source (the voice checker header is not shared).
- This branch was created from main at c30e10b3 and merged two in-progress predecessors at their fixed contract
  commits: MG-728 (reference checkers) at 695fa545 (its contract after the MG-728 red team: B5 independence rule,
  input validation list with exits 5 and 1, B4 scoring reading; this replaces the earlier pin b94d0e26) and MG-736
  (key-estimate module) at 42db65f1, so that MG-728's contracts/reference-cli.md and spec.md and MG-736's
  contracts/key-estimate-api.md could be read. Only the spec phase (specify through analyze) runs now. Implementation
  waits until MG-728 and MG-736 are reported done; before implementing, the branch merges main again and re-reads both
  contracts, and any difference is fixed in this spec and plan first.
- Disclosure (B5, 2026-12-05): while listing the headings of MG-728's spec.md at 695fa545 with a search command, the
  output also printed the rows of its "Reading decisions" table (RD1-RD15). No file under scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move)
  was opened. The decisions of this spec come from the frozen definitions and are written without reference to those
  rows; the research red team is told of this exposure so it can weigh it.
- Owner rule (2026-12-05): after the research red team reviews this spec, every finding gets a written disposition in
  `redteam-dispositions.md` in this directory before the branch is merged.

## Why

Today the product can name a cadence only from a declared chord map (roman-numeral strings), so a "cadence check" of a
generated song partly checks the plan against itself: if the notes do not realise the declared chords, nobody sees it.
Research needs cadences checked on what sounds (C02-R3, C17-R3): the bass and the soprano at each phrase end, labelled
as chords in a key estimated from the notes alone, and classified by the frozen cadence definition. The declared
chord-map reading stays as a second, separately reported mode, so the two can be compared and the seam metrics
(MG-756, R6-014) and experiment E17 can use the realised reading as a held-out measure. Basis: Huron 2001
(doi:10.1525/mp.2001.19.1.1); Krumhansl & Kessler 1982 (doi:10.1037/0033-295X.89.4.334); Temperley 1999
(doi:10.2307/40285812); Albrecht & Shanahan 2013 (doi:10.1525/mp.2013.31.1.59); cadence types per the frozen theory
definitions section 11 (Hutchinson, Open Music Theory).

**Who**: people and agents using the MidiGenesis CLI and MCP tools (through the later studio theory CLI, MG-757), and
experiment runners (E17, E51, E52) and the seam metrics feature (MG-756).

## Terms

- **Frozen definitions**: docs/lab/engineering/rounds/round6/contracts/theory-definitions.md (MG-725, sha256 recorded in
  tests/r6/theory/fixtures/manifest.json). Its section 2 conventions (time, voices and role order, chord map, roman
  vocabulary, bass, phrase ends) and section 11 (`cad.type`) are normative for this feature.
- **Cadence finding**: one `mg.theory.finding/1` object (frozen definitions section 15) with rule id `cad.type`, subtype
  `PAC`, `IAC`, `HC`, `PC`, `DC` or `none`, located at the phrase-end tick, voices (highest, lowest), severity `info`,
  `label_source` `checker`, and the section 11 evidence (key, penultimate and final roman, bass pitches, top pitch,
  `iac_reason`, `none_reason`).
- **Not-applicable entry**: an entry saying why a rule or a phrase end was not checked: rule level (no location) or
  location level (at a phrase-end tick), each with a reason word.
- **Mode**: `realised_notes` or `chord_map`. The two modes are computed independently and reported as two separate
  reports; neither report reads the other's inputs.
- **Realised span**: the stretch of time whose sounding notes are labelled as one chord in the realised mode: the
  *final span* starts at the phrase-end tick; the *penultimate span* ends there (exact bounds in FR-006).
- **Chord labeller (notes-to-chord labeller)**: names the chord of one realised span as a roman numeral of the key, or
  answers `unlabelled` with a reason; it never guesses.
- **Planted ambiguous span**: a span constructed by this feature (tests/r6/theory/cadence/) whose sounding notes have no
  single best-fitting chord under FR-007; its expected answer is `unlabelled` with a stated reason.
- **Unambiguous development-split span**: the penultimate and final span at every phrase end of every
  development-split cadence passage (MG-725 dev split: the 12 `cd.*` positives, the 12 `hn.cadence_*` hard negatives and
  the worked examples `we-11a`..`we-11g`); its planted roman is the chord map's roman for that span (after the frozen
  same-chord merge).

## Clarifications

### Session 2026-12-05

- Q: Key source? → A: The single key module (MG-736, R6-177) in `notes_only` mode for the realised mode; the declared
  key (the key in effect at the phrase end) for the chord-map mode.
- Q: Phrase ends? → A: Section ends and declared phrase boundaries from the plan; unknown boundaries are reported as
  such (a location-level not-applicable entry, never a guessed tick).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

Applied in: Q1 -> FR-004, FR-005, User Story 2 scenario 5; Q2 -> FR-010, User Story 1 scenario 8, FR-011a
(`unknown_phrase_end`, `no_phrase_end`); Q3 -> FR-016. Further defaults found by the coverage scan (coverage floor,
realised span bounds, voice order of undeclared songs, labeller candidate set) are reversible lead decisions in
plan.md `Assumptions`, not new questions (preamble S2).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Cadences classified at phrase ends from what sounds and from what was declared (Priority: P1)

An experiment runner or agent gives a song (notes, optional chord map, declared key, sections or declared phrase
boundaries) and gets back two cadence reports, one per mode, each listing exactly one cadence finding or one
not-applicable entry per phrase end, located by tick, bar and beat, in the shared finding schema.

**Why this priority**: this is the feature's purpose (C02-R3, C17-R3); the seam metrics and E17 consume it.

**Independent Test**: `core.r6_theory_cadence_checker` runs both modes on every development-split cadence passage and
compares the findings with the passage labels by the frozen matching rule (rule id, subtype, voices, tick,
`iac_reason`, `none_reason`).

**Acceptance Scenarios**:

1. **Given** a development-split cadence passage with a planted cadence (`cd.pac`, `cd.iac_*`, `cd.hc`, `cd.pc`,
   `cd.dc`, `cd.pac_appoggiatura`) and its construction key, **When** the chord-map mode runs with the declared key,
   **Then** its findings equal the passage's expected findings.
2. **Given** the same passage, **When** the realised-notes mode runs with the construction key supplied as an explicit
   key, **Then** its findings equal the passage's expected findings (subtype, voices, tick, `iac_reason`,
   `none_reason`).
3. **Given** a hard-negative passage (`hn.cadence_v7_end`, `hn.cadence_v_inverted_end`, `hn.cadence_v_departure`,
   `hn.cadence_midphrase`), **When** either mode runs, **Then** the only cadence finding at the phrase end has subtype
   `none` with the labelled `none_reason`, and no cadence finding appears at any tick that is not a phrase end.
4. **Given** worked examples `we-11a`..`we-11g` of the frozen definitions, **When** either mode runs (realised mode
   with the stated key), **Then** each gives the subtype and reasons the definitions state.
5. **Given** a song without a chord map, **When** the chord-map mode runs, **Then** it reports a rule-level
   not-applicable entry `no_chord_map` and no finding, while the realised mode still reports its findings.
6. **Given** a phrase end whose chord-map span is unknown (outside the roman vocabulary or a gap), **When** the
   chord-map mode runs, **Then** that phrase end gets a location-level not-applicable entry `unknown_chord` and no
   finding.
7. **Given** a development-split cadence passage, **When** the realised mode runs with its default key source
   (`notes_only` from the key module), **Then** the report names the key used and its source `notes_only`, the key
   equals the key module's `notes_only` result for that song, and on every passage where that key equals the
   construction key the findings equal the expected findings; passages where the keys differ are listed in the
   evidence with both keys (never counted as passes).
8. **Given** a song whose sections give the phrase ends and no declared phrase boundaries, **When** either mode runs,
   **Then** every section end yields exactly one finding or one location-level not-applicable entry in that mode, and
   an end whose phrase-end tick cannot be found is reported `unknown_phrase_end`.
9. **Given** a song whose notes give an undefined `notes_only` key (the key module reports it undefined, for
   example a song with no pitched note), **When** the realised mode runs with its default key source, **Then** it reports the rule-level
   not-applicable entry `no_key` and no finding (a key is never invented); **and Given** a song whose key is not
   declared, **When** the chord-map mode runs, **Then** it reports `no_key` the same way.
10. **Given** a song with a polyphonic track (two of its notes overlap, for example a pad playing chords), **When**
    either mode runs, **Then** each report carries `scope: diagnostic_polyphonic` and the evidence lists the
    polyphonic tracks; **and Given** a dev passage, **Then** the scope is `declared_voices` and the test output reports
    the counts per texture (chorale, pop, worked example) separately (FR-018); **and Given** a song with an onset off
    the grid, **Then** the scope is `diagnostic_unquantised` with the off-grid count (M6).
11. **Given** the constructed classifier table (FR-021), **When** both modes run (realised with the supplied key),
    **Then** every row gives its expected subtype, `iac_reason` and `none_reason`.
12. **Given** the harmonic-change fixtures (FR-024), **When** the realised mode runs, **Then** its spans and findings
    equal the expected ones (driving bass: PAC, not I -> I; held-bass six-four: penultimate V and PAC; shifted onsets:
    same spans and findings; humanised next-section attack: no 5-tick final span).
13. **Given** each dev passage, **When** it is scored, **Then** the shared exact-multiset scoring rule applies
    (FR-020): for the 12 hard negatives the `cad.type` findings equal `expected` (one `none`) exactly.

### User Story 2 - The realised mode reads only the notes (Priority: P1)

A researcher needs proof that the realised mode does not read the declared chord map, so that a realised cadence check
is not the plan checking itself.

**Why this priority**: the named failure of the feature ("the realised-notes mode reads the chord map") makes the
evidence circular.

**Independent Test**: `core.r6_theory_cadence_modes` perturbs only the chord map of each test song and compares the
two reports before and after.

**Acceptance Scenarios**:

1. **Given** a song and a copy that differs only in its chord map (romans changed, spans shifted, or the map removed),
   **When** the realised mode runs on both with the same key source, **Then** the two realised reports are
   byte-identical in canonical form.
2. **Given** the same pair, **When** the chord-map mode runs on both, **Then** the chord-map reports differ at the
   perturbed phrase ends (sensitivity check: the test would notice a mode that ignores its own input).
3. **Given** a song and a copy that differs only in inner-voice notes (neither the highest nor the lowest voice) of
   the final span at one phrase end, changed so that the sounding chord is a different chord (for example the third
   of the final tonic replaced by a non-chord pitch class in every inner voice that holds it), **When** both modes run
   on both, **Then** the realised finding at that phrase end changes while the chord-map report stays byte-identical
   (the chord-map mode reads only the chord map, the declared key and the bass and top pitches).
4. **Given** any song, **When** both modes run, **Then** the result holds two separate reports named `realised_notes`
   and `chord_map`, each with its own key, key source, findings and not-applicable entries, and no finding mixes the
   two.
5. **Given** a song and a copy that differs only in its declared key, **When** the realised mode runs with the
   `notes_only` key source, **Then** the realised report is byte-identical (the declared key is never read by the
   realised mode).

### User Story 3 - Notes-to-chord labeller that never guesses (Priority: P1)

The realised mode needs a chord name for the penultimate and the final span of each phrase end. A researcher needs the
labeller to name the planted chord on every unambiguous span and to say `unlabelled` (with a reason) when the notes do
not determine one chord.

**Why this priority**: the frozen cadence classifier works on roman numerals; a guessing labeller would plant false
cadences.

**Independent Test**: `core.r6_theory_chord_labeller` runs the labeller on every unambiguous development-split span and
on the planted ambiguous spans.

**Acceptance Scenarios**:

1. **Given** every unambiguous development-split span (penultimate and final span at each phrase end of the dev
   cadence passages and worked examples) and the construction key, **When** the labeller runs, **Then** it returns the
   planted roman numeral on every span (100%, no exception list).
2. **Given** each planted ambiguous span (FR-008: open fifth without a third, a fully diminished seventh with no root
   in the key's vocabulary over a bass outside the chord, a chromatic cluster, an empty span, an augmented triad over a bass outside the chord), **When**
   the labeller runs, **Then** it returns `unlabelled` with the reason the span plants (`no_template`, `tie`,
   `low_coverage`, `empty`).
3. **Given** a cadential six-four span (tonic triad with the fifth in the bass), **When** the labeller runs, **Then**
   it names the sounding chord (I or i), never V (frozen convention).
4. **Given** a span whose best chord is outside the frozen roman vocabulary (for example an applied dominant),
   **When** the labeller runs, **Then** the roman is reported as `unknown` (not `unlabelled`) and the realised mode
   reports that phrase end `unknown_chord`, as the chord-map mode does.
5. **Given** a non-chord tone shorter than the chord tones in a span (worked example we-11f: D5 for one beat over I;
   the `cd.pac_appoggiatura` passages plant chord tones only, a fixture-name issue sent to MG-874), **When** the
   labeller runs on the final span, **Then** it still names I.
6. **Given** a passing tone (off the beat, at most half the span) that would complete a seventh chord (I + passing A,
   IV + passing D, V + passing F), **When** the labeller runs, **Then** it names the triad (I, IV, V), never Am7, ii7 or
   V7 (FR-007 seventh-superset rule).

### Edge Cases

- A phrase end at tick 0 (no penultimate span): location-level not-applicable `unknown_chord` in the chord-map mode and
  `no_penultimate` in the realised mode.
- The lowest voice rests at a span's onset: that span's bass is none (frozen §2 "none when that voice rests there"),
  so it is neither root position nor a chord tone (no PAC, IAC or HC; reading decision R2).
- The highest voice has no note in the final span and none ending into it: top none (`iac_reason` `no_top`).
- The `notes_only` key is undefined (empty or flat passage): the realised mode reports rule-level not-applicable
  `no_key` and no finding; a key is never invented.
- The `notes_only` key is tied for first place: the realised mode reports rule-level `no_key` with detail `tied` and the
  tied keys; it never classifies with one of them (red-team m5).
- Two phrase ends closer than one span apart: each is checked on its own spans; the final span of the earlier one ends
  at the later phrase end.
- Percussion tracks (GM channel 10) are never voices and never sound in a span.
- Key changes: the chord-map mode uses the declared key in effect at the phrase-end tick; the realised mode uses one
  `notes_only` key for the whole song (MG-736 estimates per composition) and says so in the report.
- Duplicate phrase-end ticks are checked once; ticks beyond the song end are `unknown_phrase_end`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (two modes): The feature MUST provide one Qt-free cadence checker with two modes, `realised_notes` and
  `chord_map`, run on one song and returned as two separate reports in one result. Each report names its mode, the key
  it used, the key source (`notes_only`, `supplied` or `declared`), the frozen definitions sha256, its findings and its
  not-applicable entries.
- **FR-002** (finding schema): Every cadence finding MUST be an `mg.theory.finding/1` object exactly as frozen
  definitions section 15 states (rule id `cad.type`, subtype, definitions sha256, tracks, voices (highest, lowest),
  bar, beat, tick, severity `info`, evidence, `label_source` `checker`). The realised mode's evidence additionally holds
  the two realised spans (start and end ticks), the labeller result of each (roman or `unlabelled`, reason, coverage)
  and the key-module result it used. Extra evidence fields never change the frozen matching fields.
- **FR-003** (classification): Both modes MUST classify by the frozen section 11 table, first matching row wins: PAC,
  IAC (with `iac_reason`), DC, PC, HC, none (with `none_reason`). Every phrase end with two known spans gets exactly one
  cadence finding (subtype `none` included); a V -> I that is not at a phrase end is never a finding. The existing
  product cadence classifier (cadence family authentic, plagal, half, deceptive, none) is reused and its family is
  recorded in the evidence; where it disagrees with the frozen table (for example a final V7, which it calls half and
  the frozen table calls `none`, `v7_final`), the frozen table decides and the disagreement is listed in the contract.
- **FR-004** (chord-map mode inputs): The chord-map mode MUST read the declared chord map (after the frozen
  same-chord merge), the declared key in effect at each phrase end and the realised bass and top pitches as frozen
  section 11 defines them (bass = the lowest voice's pitch at the span onset; top = the highest voice's last note with
  onset in the final span, else its note sounding at tf - 1 when that note's onset is in the penultimate span). Apart from the
  voice order of FR-011 (mean pitch per track when no order is declared), it MUST NOT read any other note (inner
  voices, or the outer voices beyond the bass and top readings) and MUST NOT read the key-module result. With no chord map it reports only rule-level `no_chord_map`.
- **FR-005** (realised mode inputs): The realised mode MUST read only the notes of the song, the phrase ends and its
  key; it MUST NOT read the chord map or the declared key. Its key is by default the MG-736 key module's `notes_only`
  result (default options of that mode); a caller may instead supply an explicit key, which is then reported with key
  source `supplied`. A key result that is not from the `notes_only` mode is refused (error `cadence.key_not_notes_only`).
- **FR-006** (realised spans cut at harmonic change; red-team B1, lead decision 2026-12-05, reversible): the realised
  mode MUST segment the notes by harmonic change, never by bass-note onsets. The time axis is cut into beat windows
  (beat length from the time map), with extra cuts at every phrase-end tick and section boundary; each window is
  labelled by the labeller (FR-007). A *harmonic span* is a maximal run of consecutive windows with the same label
  (same status, roman, root and quality; `unlabelled` windows merge only with windows of the same reason) that crosses
  no phrase end and no section boundary. For a phrase end tf, the realised *final span* is the harmonic span starting at
  tf (it ends at the next label change, the next phrase end, the section end or the song's last note end, whichever is
  first; there is no fixed one-bar cap), and the realised *penultimate span* is the harmonic span ending at tf (it
  starts at the previous label change, not earlier than the previous phrase end). Each span takes its windows' common
  label. A bass note held across a label change (a cadential six-four over a held dominant bass) and a bass that
  re-strikes every eighth note under one chord MUST NOT split or merge spans; onsets 5 to 30 ticks off the grid MUST
  NOT create extra spans when the harmony does not change. Phrase end at tick 0: no penultimate span
  (`no_penultimate`). This rule is MG-753 scope: the feature does not pass without it and its fixtures (FR-024).
- **FR-007** (chord labeller): The labeller MUST name one span as follows: the duration (in ticks, clipped to the span)
  of every sounding pitch class of every non-percussion voice is summed; a candidate chord is any root (12) with a
  quality among major, minor, diminished and augmented triads and dominant, major, minor, half-diminished and fully
  diminished seventh chords; a candidate is eligible when its root and third sound in the span (and, for a seventh
  chord, its seventh too). A seventh chord that contains an eligible triad candidate (a seventh superset, for
  example Am7 over C-E-G) is eligible only when the pitch class it adds to that triad is a chord tone by duration (it
  sounds for more than half of the span) or by metrical weight (it sounds at the span onset and lasts at least one
  beat); otherwise only the triad competes, so a passing tone never turns a triad into a seventh chord (red-team M3,
  lead decision 2026-12-05, reversible). Its coverage is the summed duration of its pitch classes over the span's total; the best
  candidate has the highest coverage (ties within 1e-9). Ties between different candidates are broken in two steps:
  first by the key (when exactly one tied candidate has a roman in the frozen vocabulary, it wins; this names an
  inverted leading-tone seventh as viio7), then by the bass (the candidate whose root is the span's bass pitch class
  wins); if none or more than one remains, the answer is `unlabelled` with reason `tie`. Other `unlabelled` reasons: `empty` (nothing sounds), `no_template` (no eligible
  candidate), `low_coverage` (best coverage below the coverage floor, default 2/3). The reasons are checked in the order `empty`,
  `no_template`, `low_coverage`, `tie`, so each span has exactly one reason. A labelled chord is named as a roman
  numeral of the key in the frozen vocabulary (section 2); a chord outside that vocabulary is `unknown`. The labeller
  never returns a chord it did not select by this rule.
- **FR-008** (planted ambiguous spans): The feature MUST ship a planted set of ambiguous spans for the labeller test,
  at least one per `unlabelled` reason (`empty`, `no_template`, `tie`, `low_coverage`), including an open fifth, a
  fully diminished seventh with no root in the key's vocabulary over a bass outside the chord, an augmented triad over
  a bass outside the chord and a chromatic cluster, each with its expected reason; at least one span whose best chord is outside the vocabulary
  (expected `unknown`); and the passing-tone controls I + passing A, IV + passing D and V + passing F (expected I, IV,
  V; red-team M3).
- **FR-009** (realised classification): In the realised mode the labeller's romans take the place of the chord map's:
  a penultimate or final span that is `unlabelled` gives the location-level not-applicable entry `unlabelled_span`
  (with the labeller reason), a span labelled `unknown` gives `unknown_chord`; otherwise the frozen section 11 table
  applies with the realised bass and top. The realised mode never falls back to the chord map.
- **FR-010** (phrase ends): Phrase ends MUST come from the caller's declared phrase boundaries when given (the fixture
  `phrase_ends`, or plan boundaries; a declared empty list is used as is and gives rule-level `no_phrase_end`, with no
  fallback to sections), else from the song's section ends. For a section end E, the phrase-end tick is, in the
  chord-map mode, the onset of the merged chord span sounding at E - 1, and in the realised mode the onset of the
  harmonic span (FR-006) containing E - 1; when it cannot be found (no span, nothing sounds at E - 1) the end is
  reported `unknown_phrase_end` at E. Section-derived entries are keyed by section end: when two section ends give the
  same phrase-end tick, the later one is `unknown_phrase_end` at its E with detail `shared_phrase_end`, so every
  section end keeps exactly one entry (red-team m6). No phrase ends at all gives rule-level `no_phrase_end`.
- **FR-011** (voices): Voice order follows the frozen convention: when the song declares role order (fixture passages:
  track order), it is used as is; otherwise (product songs) the non-percussion tracks are ordered by their mean pitch,
  highest first, ties by track index, and the report records `voice_order: declared|mean_pitch`. Finding `voices` are
  the names of the highest and lowest voice and `tracks` their 0-based indexes in the voice order used (frozen §15
  "0-based voice indexes in role order"); the evidence adds `composition_tracks`, the Composition's own track indexes,
  when the order is not declared.
- **FR-011a** (not-applicable vocabulary): Rule level: `no_chord_map` (chord-map mode), `no_key` (key undefined, no
  declared key, or a `notes_only` key tied for first place, detail `tied`; a tied key is never used to classify,
  red-team m5), `no_phrase_end`. Entries may carry a `detail` word (labeller reason, `tied`, `shared_phrase_end`). Location level: `unknown_chord`, `unlabelled_span` (realised only),
  `no_penultimate` (realised only), `unknown_phrase_end`. No other reason words.
- **FR-012** (determinism): The same song and options MUST give byte-identical canonical JSON reports (sorted keys) on
  repeated runs; no clock, randomness or locale enters a report.
- **FR-013** (pure and Qt-free): The checker and labeller MUST be pure functions in the Qt-free core (no file, network
  or clock access, no Qt), proven by the core-only build and `governance.qt_free_core`.
- **FR-014** (no product exit codes): This feature adds no command line and no exit code; results are data. The studio
  theory CLI (MG-757) later exposes it within the existing R6-061 exit classes; verdicts stay in result fields.
- **FR-015** (existing behaviour unchanged): The existing cadence classifier and every existing metric value, golden
  and fixture hash MUST stay unchanged (no edit to the frozen definitions or MG-725 fixtures).
- **FR-016** (offline and privacy): No outbound connection, no provider call, 0 USD. Reports, test output and evidence
  hold only musical data, options and hashes: no credentials, no personal data, no absolute user paths.
- **FR-017** (independence rule B5, research red team, binding): the MG-728 reference must stay an independent oracle.
  Work on this feature (spec, plan, implementation, tests) MUST NOT open or read scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) or
  the reading-decisions and adjudication sections of MG-728's protocol and spec, and MUST NOT copy from them. MG-753
  may use the reference only through its `check` command line as described in MG-728's contracts/reference-cli.md
  (pinned at 695fa545), and only as an external oracle (a subprocess whose JSON output is compared); no product code
  depends on it. The three named tests do not need it; the comparison of the chord-map mode with the reference on the
  dev cadence passages is reported as inter-implementation agreement, never as accuracy. A reference exit other than 0
  (1 internal error, 5 validation, for example a phrase end that is not a chord-span onset) is recorded as "oracle not
  applicable" for that passage, never as a product failure or pass.

- **FR-018** (research ruling M10, binding, docs/lab/eng-support/redteam-verification.md on research/paper 55902b36):
  until MG-874 item 2 (a declared, versioned voice-separation step for polyphonic pad tracks) lands, cadence findings
  on songs where any voice track is polyphonic (two notes of one track overlap in time) are diagnostics, not product
  verdicts: such a report carries `scope: diagnostic_polyphonic` (else `scope: declared_voices` for fixture passages
  with a declared voice order, or `scope: monophonic_tracks`). Bass and top on a polyphonic track follow frozen §11
  with one stated reading (red-team M2 e): the bass is the lowest pitch of the lowest track sounding at the span onset;
  the top is taken by the §11 last-onset rule on the highest track, and among that track's notes with that last onset
  the highest pitch (the same for the tf - 1 fallback). Humanised timing (red-team M6): a song with any non-percussion
  note onset or end off the grid (not a multiple of PPQ/4 or PPQ/6) gets `scope: diagnostic_unquantised` with the
  count `off_grid_notes`; it takes precedence over `diagnostic_polyphonic`, and `scope_flags` lists every flag that
  applies. Quantising performed MIDI is out of scope (frozen §2 "Input scope"; MG-742/MG-874). Findings based on the leading tone or the upper voices are never applied to
  polyphonic pad tracks as verdicts. Pop-texture results are kept separate: every test and evidence count is reported
  per texture (chorale, pop, worked example, product song), never pooled into one figure. Explicit scope of cadence
  detection on pop textures: it is defined only for the MG-725 pop fixtures (monophonic voices M, C1-C3, Bs in declared
  role order) and, as diagnostics, for product songs; it makes no claim about pop practice beyond the frozen
  definitions (frozen definitions section 16: pop findings are a convention).
- **FR-019** (research ruling M5, binding limitation): an appoggiatura or other non-chord tone sounding at a chord
  change (tc) is a known false-positive class until MG-874 lands. In the realised mode it can change the labelled chord
  of a span (or make it `unlabelled`) and so the cadence finding. In the chord-map mode the frozen top reading already
  resolves an appoggiatura that resolves inside the final span (we-11f); only a non-chord tone that is itself the
  highest voice's last onset in the final span changes the top (red-team m7). In the realised mode a non-chord tone
  that fills a whole beat at a span onset counts as a chord tone by metrical weight (FR-007) and is part of this
  limitation. The feature lists this limitation in its contract and reports;
  the realised report carries `limitations: ["appoggiatura_at_tc"]` and no test treats such a case as settled beyond
  the frozen top reading (we-11f).

- **FR-020** (scoring, red-team M5): dev passages are scored by the "Shared exact-multiset scoring rule" of MG-728's
  contracts/reference-cli.md (commit 481d4333 on feat/mg-728-theory-checkers): per scored rule the multiset of
  findings equals the `expected` entries exactly (nothing missing, nothing extra, duplicates counted); an
  `expected_absent` rule without `expected` entries has no finding; a rule listed in both (the 12 `hn.cadence_*`
  labels) is scored by `expected` only. Label content (filling `expected_absent` and not-applicable entries on the
  MG-725 labels, the `cd.pac_appoggiatura` fixture name, the we-10c chord-map bass) goes to MG-874.
- **FR-021** (classifier table coverage, red-team M4): every row and every reason of the frozen §11 table MUST have at
  least one constructed passage with its expected finding, run in both modes (realised with the supplied key): PAC;
  IAC for each `iac_reason` alone and a multi-reason case (`inversion` + `soprano_not_tonic`), `no_top` through the
  tf - 1 fallback and with no top at all, `leading_tone_chord` for viio -> I and viio7 -> I; V7 -> I; DC for V -> vi
  and V7 -> vi (minor V -> VI); PC for IV -> I and iv -> i; HC; none for `v7_final`, `inverted_v_final`, an inverted
  V7 final (`v7_final`, first reason in table order), `v_to_iv` (V -> IV and V -> iv) and `other` (tonic pedal under V
  -> I, viih7 -> I); a final I6 (IAC `inversion`); bass none at a span onset; minor v -> i (`unknown_chord`); a merged
  penultimate span whose bass changes inside it; voice crossing at the phrase end (voices by role order).
- **FR-022** (rule scope, red-team m9): this feature checks `cad.type` only. The leading-tone and seventh rules
  (`vl.unresolved_leading_tone`, `vl.unresolved_seventh`) and every other voice-leading rule belong to MG-742.
- **FR-023** (consumer rule, binding for MG-756 seam metrics and E17/MG-785, red-team B1 and M6): until MG-753 has
  passed with the FR-024 fixtures, song-level realised results are diagnostic only. After that, consumers MUST exclude
  boundaries whose report scope is `diagnostic_polyphonic` or `diagnostic_unquantised` from any primary, or report them
  separately with their counts; they never pool them silently. The contract states this rule.
- **FR-024** (harmonic-change fixtures, red-team B1): the feature MUST ship constructed realised-span fixtures with
  expected spans and findings: a driving eighth-note bass under V -> I (one span per chord, PAC at the planted phrase
  end, never I -> I); a cadential six-four over a held dominant bass (I64 -> V -> I with the bass G held under I64 and
  V: penultimate V, PAC, as in the chord-map mode); the same passages with every onset shifted by +-5, +-15 and +-30
  ticks (same spans and findings, scope `diagnostic_unquantised`); a humanised next-section attack 5 ticks before the
  section end (no 5-tick final span).

### Reading decisions

Added 2026-12-05 after the research ruling on the RD1-RD15 exposure (docs/lab/eng-support/redteam-verification.md on
research/paper 5907091a). One row per reading decision MG-753 makes. "Basis" quotes the frozen definitions
(theory-definitions.md, "§") or names the red-team finding or contract. "MG-728 RD" names the matching row of MG-728's
table as seen in the exposure. `rd-exposed` marks a decision that matches an RD and has no frozen sentence that settles
it; both rows marked so were written after the exposure.

| # | MG-753 decision | Basis | MG-728 RD | mark |
|---|---|---|---|---|
| R1 | Bass of a span = lowest voice's pitch at the span onset, read from the notes; the chord map's bass field is never read | §2 "The *bass* of a span is the lowest voice's pitch at the span's onset" | RD13 | |
| R2 | Bass none (the lowest voice rests) is neither root position nor a chord tone, so no PAC, IAC or HC | §2 "(none when that voice rests there)"; §11 "*Root position* of a span: its bass pitch class equals the chord root" | RD1 | |
| R3 | Minor v -> i: v is outside the minor vocabulary, so the span is `unknown_chord`, not a `cad.type` finding | §2 minor vocabulary has no v and "A span whose roman is outside this vocabulary ... is `unknown`"; but §11 says "a minor v -> i is no cadence", which could also be read as subtype `none`. I picked the RD2 reading after the exposure | RD2 | rd-exposed |
| R4 | No merged span starting at the phrase end, or none ending there, gives `unknown_chord` | §11 "the final span starts at tf, the penultimate span is the span ending at tf (both known, else not applicable with `unknown_chord`)" | RD3 | |
| R5 | A gap in the chord map is an unknown span | §2 "and so is a gap in the chord map" | RD4 (gap part) | |
| R6 | `iac_reason` lists every unmet PAC condition, sorted; viio and viio7 add `leading_tone_chord` | §11 IAC row "`iac_reason` lists every unmet PAC condition"; §15 "`iac_reason` (sorted list)" | RD11 | |
| R7 | Top on the tf - 1 fallback is the pitch of the held note; none when neither reading applies | §11 "its note sounding at tf - 1 when that note's onset is in the penultimate span; otherwise top is none" | RD12 | |
| R8 | Key undefined or not declared gives rule-level `no_key`; a key is never invented | §12.3 "a key is never invented"; MG-728 contract "no_key (key null)" | RD10 (key-null part) | |
| R9 | Not-applicable entries are objects {rule_id, tick, reason} (rule level: tick null) | MG-728 contracts/reference-cli.md result example and "Not applicable" section | RD15 | |
| R10 | Labeller weights are integer ticks per pitch class, in the fixed order 0..11 | No frozen sentence for the labeller (§12 uses "total duration in beats" for the key vector only). Written in plan.md and data-model.md after the exposure | RD14 | rd-exposed |
| R11 | Classification by §11 row order; `classifyCadence` gives only the `family` evidence | §11 "Classified in this order ... the first row that matches gives the finding" | none | |
| R12 | Same-chord merge before the span lookup | §2 "consecutive spans with the same roman and the same pitch classes are merged into one span" | none | |
| R13 | Realised spans (FR-006), labeller rule (FR-007), phrase ends from section ends (FR-010), voice order by mean pitch (FR-011) | MG-753's own, recorded as plan assumptions A1-A5; plan entry "pitch-class template match ... ties broken by the bass note" | none | |
| R14 | Polyphonic tracks give diagnostic-only reports; pop results reported separately (FR-018) | research ruling M10 (redteam-verification.md, 55902b36); §16 "until then pop findings are a convention" | none | |
| R15 | Appoggiatura at a chord change is a listed false-positive class (FR-019) | research ruling M5; §11 "The top reading (last onset in the final span) makes an appoggiatura ... resolve before the top is taken" | none | |

| R16 | (M2 a) A phrase end that is no longer a span onset after the same-chord merge gives `unknown_chord` | §11 "the final span starts at tf ... (both known, else not applicable with `unknown_chord`)" applied after §2 "Before any check, consecutive spans ... are merged" | RD3 | |
| R17 | (M2 b) `none_reason` precedence: the first reason in the §11 listing order that applies (`v7_final`, `inverted_v_final`, `v_to_iv`, `other`); an inverted final V7 is `v7_final`; a final V whose bass rests is `inverted_v_final` (not root position, R2) | §11 none row lists "`v7_final` (final V7), `inverted_v_final` (final V not in root position), `v_to_iv` ..., `other`"; reading the listing order as precedence is MG-753's own (no frozen sentence states precedence) | none | |
| R18 | (M2 c) minor v -> i | see R3 | RD2 | rd-exposed (same as R3) |
| R19 | (M2 d) viih7 -> I is `none` `other`, not IAC | §11 IAC row: penultimate "V, V7, viio, viio7" (viih7 not listed) | none | |
| R20 | (M2 e) Top on a polyphonic highest track: the §11 last-onset rule on that track, highest pitch among notes with that onset | §11 "*Top*: the pitch of the highest voice's last note with onset in the final span"; the choice among simultaneous onsets is MG-753's own (FR-018) | none | |
| R21 | (M2 f) A declared empty `phrase_ends` list gives `no_phrase_end`, no fallback to section ends | §2 "Phrase ends ... supplied by construction in the fixtures"; MG-728 contract `no_phrase_end` for cad.type | none | |
| R22 | (M2 g) Finding `tracks` are 0-based indexes in the voice order used; Composition track indexes go to `composition_tracks` | §15 "`tracks` ... 0-based voice indexes in role order (the index in the plain note list)" | none | |
| R23 | Realised spans cut at harmonic change (FR-006) | red-team B1, lead decision 2026-12-05 | none | |
| R24 | Seventh-superset rule (FR-007) | red-team M3, lead decision 2026-12-05 | none | |
| R25 | A tied `notes_only` key gives `no_key` detail `tied` | red-team m5; §12.3 "a key is never invented" | none (RD8/RD9 rank keys; neither covers using a tied key) | |
| R26 | Section-end entries keyed by section end (`shared_phrase_end`) | red-team m6 | none | |
| R27 | Off-grid onsets give `diagnostic_unquantised` | red-team M6; §2 "Input scope (convention). The input is quantised and legato" | none | |
| R28 | (implement, reversible lead decision 2026-12-05) Realised bass and top tolerate onsets within PPQ/16 ticks (30 at 480) of a span edge: a lowest-voice note starting in (t, t + 30] replaces a note ending there or a rest at t; top onsets in the last 30 ticks of the final span are left out. On quantised input (grid PPQ/4 or PPQ/6) no onset lies that close to a grid point, so both equal the frozen readings; the chord-map mode always uses the frozen readings | FR-024 needs the same findings for onsets shifted +-5..30 ticks and for a next-section attack 5 ticks early | none | |
| R29 | (implement, reversible lead decision 2026-12-05) A chord-map span declared without a roman (MGL harmony written with chord symbols) is named from its declared root and pitch classes by the plan §Labeller naming table; a declared roman is used as is | §2 chord map "(tick, duration, roman, root pitch class, pitch classes ...)"; without it every R6-004 song would be `unknown_chord` at every phrase end | none | |
| R30 | (implement, reversible lead decision 2026-12-05) Percussion = GM channel 10 or a Drums or Percussion track role (the product metrics' own drum test) | spec Edge Cases "Percussion tracks (GM channel 10) are never voices"; compiled MGL drum tracks carry the Drums role | none | |

`rd-exposed` decisions: 2 (R3, R10; R18 restates R3).

### Limitations

- Appoggiaturas and other non-chord tones at a chord change (M5, FR-019) are a known false-positive class until MG-874.
- Polyphonic pad tracks (M10, FR-018): findings are diagnostics only until MG-874 item 2; pop results are reported
  separately and are a convention of the frozen definitions.
- One `notes_only` key per song (no modulation tracking) in the realised mode.
- Humanised timing (M6): flagged `diagnostic_unquantised`, not quantised; until MG-753 passes with the FR-024 fixtures,
  song-level realised results are diagnostic only (FR-023).
- A non-chord tone that fills a whole beat at a span onset is taken as a chord tone by metrical weight (FR-007, FR-019).

### Key Entities

- **Cadence result**: two mode reports (`realised_notes`, `chord_map`), the definitions sha256 and the options used.
- **Mode report**: mode, key, key source, key-module result (realised), voice order, findings, not-applicable entries.
- **Realised span**: start tick, end tick, pitch-class durations, bass pitch, labeller result.
- **Labeller result**: roman (or `unknown`) or `unlabelled`, reason, coverage, chosen root and quality.
- **Planted ambiguous span set**: constructed spans with the expected labeller answer and reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On all development-split cadence passages (12 positives, 12 hard negatives) and worked examples
  11a-11g, the chord-map mode matches every expected finding (31 of 31 passages) and the realised mode with the
  construction key matches every expected finding (31 of 31), both scored by the shared exact-multiset rule (FR-020).
  Evidence note (red-team m8): on fixtures the realised mode receives the passage's declared `phrase_ends`, which were
  constructed with the chord map (a soft leak); product runs derive phrase ends from sections (FR-010) and the
  harmonic-change fixtures (FR-024) test that path.
- **SC-002**: No planted cadence is missed in both modes: 0 positive passages without a matching finding in either mode.
- **SC-003**: Chord-map-only perturbations leave 100% of realised reports byte-identical, and change the chord-map
  report on 100% of perturbed phrase ends.
- **SC-004**: The labeller returns the planted roman on 100% of unambiguous development-split spans and `unlabelled`
  with the planted reason on 100% of planted ambiguous spans.
- **SC-005**: Repeated runs give byte-identical reports on every test song (dev passages and the 24 R6-004 songs).
- **SC-006**: The three named tests (`core.r6_theory_cadence_checker`, `core.r6_theory_cadence_modes`,
  `core.r6_theory_chord_labeller`) pass in the Release preset (slot) and the core-release preset (lead's batch gate, rule B6), and the full Release
  suite stays green.

## Assumptions

- The MG-736 key module's `notes_only` mode and its API are as in its contract at 42db65f1 (re-read before implement).
- The MG-725 dev split and the frozen definitions are on main and never edited by this feature.
- The R6-004 songs (tests/fixtures/r6/main/songs) are used only as robustness and determinism inputs (no expected
  cadence labels exist for them).
- Only 4/4 and the frozen time conventions are in scope for the label comparisons; product songs in other meters use
  the time map's bar length for "one bar" and beat length for "two beats".
- Reversible defaults (coverage floor 2/3, voice order by mean pitch for undeclared songs, realised span bounds) are
  recorded in plan.md Assumptions.
