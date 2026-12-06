# Feature Specification: Single key-estimate module with shipped and notes-only modes

**Feature Branch**: `feat/mg-736-key-estimate`

**Created**: 2026-12-05

**Status**: Draft (red-team fold-in 2026-12-05, see [redteam-dispositions.md](redteam-dispositions.md))

**Input**: User description: "MG-736 (R6-177), preamble S1. Single key-estimate module with shipped and notes-only modes."

**Ledger**: MG-736 (Round 6 research id R6-177, theme T29 music-theory checker validation; informs paper reasons C01-R4,
C01-R3, C13-R1, C03-R3 without moving any claim reason). Kind: build. Cost: offline, 0 USD. Follow-up: MG-876 "MG-736
red-team follow-up" (reserved by the lead 2026-12-05) takes the deferred items listed under "Deferred to MG-876".

**Dependencies**: MG-644 (R6-001 bootstrap), MG-725 (R6-176 frozen theory definitions and constructed fixtures, merged),
MG-728 (R6-178 reference theory checkers, in progress), MG-651 (R6-249), MG-652 (R6-250).

**Divergence note (pipelined spec phase, 2026-12-05)**: this branch was created from main at b993e8db and then merged
the in-progress predecessor MG-728 at its fixed plan and contracts commit b94d0e26 and, after the red team, at its
updated contract commit 695fa545 (branch feat/mg-728-theory-checkers), so that MG-728's spec.md and
contracts/reference-cli.md could be read (nothing else of MG-728 was opened; FR-018). Only the spec phase (specify
through analyze) runs now; implementation waits until MG-728 is reported done, and the branch merges main again before
implementing. MG-728 is a clean-room Python reference and shares no file with this feature.

## Why

Today the product has one key estimate. On main its only product callers are the prompt-adherence key item and the
structure-adherence section key item, both with the "notes only" evidence variant; no metric calls it, and the
"notes and final chord" variant (`shipped`) has no product caller, only its unit test. One variant reads the declared
chord map, so a "realised key" check built on it would partly check the plan against itself (circular), and today's
tie rule and undefined-input behaviour differ from the frozen theory definitions. Research needs one key module whose
chord-map dependence is an explicit, selectable mode, whose profile set is selectable and cited, whose reported key
follows the frozen tie rule (D7) with key null for undefined input, and whose two deviations from pure pitch-class
counting (the bass weight and the final-chord-root boost) are documented parameters that every result reports, while
today's result stays available bit-for-bit for the existing callers. Basis: Krumhansl & Kessler 1982
(doi:10.1037/0033-295X.89.4.334); Temperley 1999 (doi:10.2307/40285812); key procedure of the frozen theory
definitions (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, section 12). The Albrecht & Shanahan
2013 profile is not part of this feature (lead decision B1, deferred to MG-876).

**Who**: people and agents using the MidiGenesis CLI and MCP tools (through the analyses that call the key module),
theory checkers and experiment runners in Round 6.

## Clarifications

### Session 2026-12-05

- Q: What is the default mode for existing callers? → A: Unchanged. Every existing call site keeps the evidence variant it
  uses on main: the adherence instrument (structure adherence) and the prompt-adherence key item keep calling the
  existing estimate's "notes only" variant; the existing estimate's default stays `shipped`; new realised-key checks
  use `notes_only` (FR-016).
- Q: Why keep the bass weight in `notes_only`? → A: It reads only notes and track roles, never the chord map; it is
  documented as a deviation from pure pitch-class counting, and E52 measures `bass_weight` 1.0 as an ablation (FR-007;
  see FR-007's file-format note for where that ablation is null by construction).
- Q: Where does the module live? → A: In the analysis module of the Qt-free core, next to the existing key estimate;
  theory checkers call it through its public header (FR-001, FR-014).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-014).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Today's key estimate stays available bit-for-bit (Priority: P1)

An existing caller (or an experiment runner) asks the key module for the `shipped` or `notes_only` mode and finds, in
the result's legacy fields, exactly the key and score the product's existing key estimate gives today, so no existing
golden or adherence result moves.

**Why this priority**: the module replaces nothing unless it is provably the same; every Round 6 comparison relies on
historical results staying put.

**Independent Test**: `core.r6_key_shipped_equivalence` compares, for every composition of the equivalence set (see
FR-011), the legacy fields of the module's result in `shipped` and in `notes_only` mode with a golden record of the
existing key estimate captured before any code change, and confirms the existing estimate still gives the recorded
values.

**Acceptance Scenarios**:

1. **Given** the golden record of the existing key estimate (both evidence variants) captured before the change on the
   equivalence set, **When** the module runs in `shipped` mode with default options on every composition of that set,
   **Then** `legacy_key` and `legacy_score` are bit-for-bit equal to the recorded "notes and final chord" values.
2. **Given** the same golden record, **When** the module runs in `notes_only` mode with default options, **Then**
   `legacy_key` and `legacy_score` are bit-for-bit equal to the recorded "notes only" values.
3. **Given** the same golden record, **When** the existing key estimate is called after the change with either
   evidence variant, **Then** it still returns the recorded tonic, mode and correlation bit-for-bit (it is now served by
   the module's legacy fields).
4. **Given** the existing regression pins and the frozen metric baseline, **When** the full Release test suite runs
   after the change, **Then** every existing metric value and golden is unchanged and no pin file is edited.
5. **Given** an empty or flat composition, **When** the existing key estimate is called, **Then** it still returns
   C major with correlation 0 (legacy behaviour), while the module's own `key` is null (US3-7).

---

### User Story 2 - Notes-only mode never reads the chord map (Priority: P1)

A theory checker estimating the realised key asks for `notes_only` mode and gets a result that depends on the notes
and track roles only, so changing the declared chord map can never change it.

**Why this priority**: this is the non-circularity the research needs (C01-R4, C03-R3).

**Independent Test**: `core.r6_key_notes_only_ignores_chords` runs the module on each composition of the equivalence
set and on chord-map variants of it (chord map removed, last chord root changed to every other pitch class, chord map
replaced by a different progression, chord map added when absent) and compares the serialised results.

**Acceptance Scenarios**:

1. **Given** a composition and a copy that differs only in its chord map, **When** the module runs in `notes_only`
   mode on both with the same options, **Then** the two results (key, score, runner-up, margin, ties, legacy fields and
   metadata) are byte-identical when serialised.
2. **Given** a composition whose last chord root differs from the estimated tonic, **When** the module runs in
   `shipped` mode on it and on a copy whose last chord root is changed, **Then** the boost is applied to the new root
   (the shipped result may change), demonstrating that only `shipped` reads the chord map.
3. **Given** a `notes_only` request with any `final_root_boost` value set, **When** the module runs, **Then** no boost
   is applied and the result metadata records `final_root_boost` as null and `final_root_boost_applied` false.

---

### User Story 3 - Frozen-definition results with cited profiles and documented parameters (Priority: P2)

A researcher or theory checker runs the key module with profile `kk` or `temperley`, with duration or onset-count
input and with `bass_weight` 2.0 or 1.0, and gets the key the frozen definitions prescribe (D7 tie rule, key null for
undefined input), with every result stating exactly which options produced it.

**Why this priority**: needed for the theory checkers, the E52 bass-weight ablation and the profile comparison; the
legacy fields already serve existing callers without it.

**Independent Test**: `core.r6_key_modes` checks the profile values of both sets against section 12.1 of the frozen
definitions, worked examples 12a-12d, the augmented-triad tie case, undefined input, the `.mid`/`.mgl` bass-role pair,
the metadata of every result, option refusals, the structure-adherence null-key case, and that no second key
estimator exists in the product sources.

**Acceptance Scenarios**:

1. **Given** each profile set (`kk`, `temperley`), **When** the test reads the module's profile tables, **Then** the
   24 major and minor values of each set equal section 12.1 of the frozen theory definitions, and the profile's status
   is `agreed_implementations`.
2. **Given** worked examples 12a, 12b, 12c and 12d of the frozen theory definitions, **When** the module runs with
   `bass_weight` 1.0, `notes_only`, duration input and the named profile, **Then** key, score, runner-up and margin
   equal the worked values to 4 decimals (12a kk: C major 0.9061, runner-up A minor 0.7142, margin 0.1919; 12a
   temperley: C major 0.8618, runner-up F major 0.6065; 12b temperley: A minor 0.6490, runner-up C major 0.6065 (the
   second-place tie with F major resolved by D7 order); 12c temperley: C major, `tied` true, tied keys [C major, C
   minor], runner-up C minor, margin 0; 12d kk: G major 0.9061, runner-up E minor 0.7142, which a wrong rotation
   direction fails).
3. **Given** an augmented triad C, E, G# in equal durations, **When** the module runs with `kk`, `notes_only` and
   `bass_weight` 1.0, **Then** `key` is C major, `tied` is true with tied keys [C major, E major, Ab major], and
   `legacy_key` is Ab major (today's first-strictly-better rule), so the two fields are shown to differ.
4. **Given** any request, **When** the module returns, **Then** the result contains `key`, `score`, `runner_up`,
   `margin`, `tied`, `tied_keys`, `defined`, `reason`, `legacy_key`, `legacy_score`, `mode`, `profile`,
   `profile_status`, `match`, `input`, `bass_weight`, `final_root_boost` and `final_root_boost_applied`.
5. **Given** the same MG-725 development passage read from its `.mid` file (no program change, so no track gets the
   Bass role) and from its `.mgl` file where that file declares a Bass-role track, **When** the module runs in `notes_only`
   at `bass_weight` 1.0, **Then** both give the same key and scores equal within 1e-12 (summation order may differ);
   at 2.0 they may differ, and the test prints how many passages differ.
6. **Given** a `bass_weight` or `final_root_boost` that is not finite or not greater than 0, or an unknown option name
   or value in the option-text form, **When** the module is asked to run, **Then** it refuses with a named error and
   computes no key.
7. **Given** an empty composition (total weight 0, including one whose notes all have zero duration) or a flat one (all
   twelve weights equal and greater than 0, after bass weight and boost), **When** the module runs with any options,
   **Then** `key`, `score`, `runner_up` and `margin` are null, `tied_keys` is empty, `defined` is false and `reason` is
   `empty` or `flat_distribution`; the legacy fields still hold C major and 0.
8. **Given** a section whose notes give a flat distribution and whose request declares C major, **When** structure
   adherence evaluates its `section.key_estimate` item, **Then** the item fails with the reason "flat pitch-class
   distribution" instead of passing.
9. **Given** the product source tree, **When** `core.r6_key_modes` scans it, **Then** key-profile values (whitespace
   and trailing `.0` normalised) and a 24-key rotation loop occur only in the key module (no second key estimator), and
   a planted copy is detected.

---

### Edge Cases

- Empty passage (total weight 0 after weighting; this includes notes of zero duration): `key` null, reason `empty`;
  a flagged result, not an error. Legacy fields: C major, 0.
- Flat distribution (all twelve weights equal and greater than 0, evaluated after bass weight and boost): `key` null,
  reason `flat_distribution`. Legacy fields: C major, 0.
- Ties (D7): scores within 1e-9 (absolute) of the best are tied; `tied_keys` lists them by tonic pitch class, major
  before minor; `key` is the first of that list; `tied` is true when there is more than one. `legacy_key` keeps
  today's rule (first strictly greater score in tonic order, major before minor, starting from -2.0) and may differ
  (augmented triad: C major vs Ab major).
- Runner-up under ties: the runner-up is the first key in D7 order among the best-scoring keys other than `key`
  (first-place tie: the second tied key, margin 0; second-place tie: the lower tonic, major first).
- Chord map empty in `shipped` mode: no boost, `final_root_boost_applied` false (as today).
- `final_root_boost` targets the last chord in the chord map's stored order (today's rule), not the latest by time;
  `final_root_boost_applied` is true whenever `shipped` has a non-empty chord map, even if that pitch class has weight
  0 (the boost then has no effect).
- Drum and other unpitched tracks never contribute (as today).
- Output keys are major or minor only; a scorer whose acceptable keys include modal labels (MG-725 K4) never gets one.

### Reading decisions

B5 exposure (research ruling 2026-12-05): this spec's author read MG-728's spec.md, including its reading-decision rows,
and cited RD8. Each MG-736 decision that touches RD8, RD9, RD10 or RD14 is listed with the frozen sentence it rests on
(docs/lab/engineering/rounds/round6/contracts/theory-definitions.md) or, where none exists, the red-team finding;
decisions without a frozen sentence are marked `rd-exposed`.

| decision (MG-736) | basis | RD | mark |
|---|---|---|---|
| `key` = lowest tonic pitch class, major before minor, among the tied keys | §12.3: "the reported key is the one with the lowest tonic pitch class, major before minor, and `tied: true`" | RD9 | frozen |
| tie tolerance 1e-9 absolute | §12.3: "Two scores are tied when \|best - score\| <= 1e-9 (an absolute tolerance, not rounding, ...)" | RD9 | frozen |
| all tied keys reported in `tied_keys` | §12.3: "All keys tied for best are reported" | RD9 | frozen |
| margin = score(key) - score(runner-up) | §12.2: "`margin` = score(best) - score(runner-up)" | RD8 | frozen |
| runner-up = first key in D7 order among the best-scoring keys other than `key` (first-place tie: the second tied key, margin 0; 12b: C major over F major) | red-team #6; no frozen sentence says which tied key is the runner-up (12b says only "F major and C major tied at 0.6065 (second place tied)") | RD8 | rd-exposed |
| output keys major or minor only | §12: "For each of the 24 keys (12 tonics x major, minor)" | RD10 | frozen |
| pitch-class vector from note durations, index 0 = C (product: ticks with `bass_weight`; Pearson is unchanged by the beats/ticks scale) | §12: "Build the 12-element pitch-class vector x (index 0 = C): the total duration in beats of each pitch class" | RD14 | frozen (product deviations FR-007, FR-008 documented) |
| flat = all 12 entries equal and greater than 0 -> key null, `flat_distribution` | §12.3: "a vector with zero variance (every pitch class equal) gives `key: null, reason: "flat_distribution"`" | RD14 | frozen |
| empty = final vector sums to 0, including a passage whose notes all have zero duration -> key null, `empty` | red-team #7; §12.3 says only "An empty passage gives `key: null, reason: "empty"`" | RD14 | rd-exposed |
| undefined input evaluated on the final vector, after `bass_weight` and `final_root_boost` | red-team #7; the frozen procedure has neither parameter | RD14 | rd-exposed |

rd-exposed count: 3.

### Traceability (scenario to test and evidence)

| scenario | test | evidence |
|---|---|---|
| US1-1, US1-2, US1-3, US1-5 | `core.r6_key_shipped_equivalence` | .autonomy/evidence/MG-736/core.r6_key_shipped_equivalence.log |
| US1-4 | existing suites unchanged: `core.metric_baseline`, `core.regression_library`, the full Release suite | .autonomy/evidence/MG-736/release-full.log |
| US3-1..US3-9 | `core.r6_key_modes` | .autonomy/evidence/MG-736/core.r6_key_modes.log |
| US2-1, US2-2, US2-3 | `core.r6_key_notes_only_ignores_chords` | .autonomy/evidence/MG-736/core.r6_key_notes_only_ignores_chords.log |

Each evidence entry records the command, exit code, log sha256 and revision (SC-005).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST have exactly one key-estimate module; every key estimate in the product (the
  prompt-adherence and structure-adherence key items today, cadence and theory checks later) MUST be computed by it.
- **FR-002**: The module MUST offer `mode` = `shipped` | `notes_only`. With default options, the result's legacy fields
  (`legacy_key`, `legacy_score`) MUST equal bit-for-bit the existing "notes and final chord" estimate in `shipped` and
  the existing "notes only" estimate in `notes_only`.
- **FR-003**: The existing key estimate MUST keep its interface and results: it returns the module's `legacy_key` and
  `legacy_score` for the corresponding mode (no second copy of the computation).
- **FR-004**: The module MUST offer `profile` = `kk` (default) | `temperley`, each with the 24 values of section 12.1 of
  the frozen theory definitions, cited by work and year with provenance and status `agreed_implementations`. The
  Albrecht-Shanahan profile is not offered (deferred to MG-876, B1).
- **FR-005**: Matching MUST be Pearson correlation (frozen definitions D6 for `kk` and `temperley`); the result records
  `match` = `pearson`.
- **FR-006**: The module MUST offer `input` = `duration` (default, as today) | `count` (each stored note counts 1,
  multiplied by `bass_weight` for Bass-role tracks).
- **FR-007**: `bass_weight` MUST be a documented parameter, default 2.0 in both modes (as shipped), selectable (1.0 for
  the ablation and for agreement with the frozen plain procedure). It applies to tracks whose role is Bass only; it
  reads the track role, never the chord map. File-format note: a track read from a standard MIDI file gets the Bass role
  only from a General MIDI bass program change (programs 32-39); the MG-725 development `.mid` files have no program
  change, so `bass_weight` is a no-op on them, while the same passages compiled from `.mgl` (`ROLE BASS`) are
  weighted. Consequently an E52 bass-weight ablation on `.mid` input is null by construction, and any comparison with
  the MG-728 reference (which implements the plain procedure) MUST run at `bass_weight` 1.0 and state the input format.
- **FR-008**: `final_root_boost` MUST be a documented parameter, default 1.25, applied only in `shipped` mode to the
  pitch class of the root of the last chord in the chord map's stored order; it MUST never be applied in
  `notes_only`. `final_root_boost_applied` is true whenever it was applied (non-empty chord map in `shipped`).
- **FR-009**: Every result MUST carry: `key` (null when undefined), `score`, `runner_up`, `margin` (null when
  undefined), `tied`, `tied_keys`, `defined`, `reason`, `legacy_key`, `legacy_score`, and the metadata `mode`,
  `profile`, `profile_status`, `match`, `input`, `bass_weight`, `final_root_boost` (value, or null in `notes_only`),
  `final_root_boost_applied`, with field names matching section 12 of the frozen theory definitions where they exist
  there.
- **FR-010**: Invalid options (non-finite or non-positive `bass_weight` or `final_root_boost`; an unknown option name or
  value, including `as`, in the option-text form) MUST be refused with a named error (`key.invalid_option`,
  `key.unknown_option`) and no estimate. The module is a library: it adds no process exit code and no CLI or MCP
  command, so the R6-061 exit-code table is unchanged. Undefined input (empty or flat) is not an error: it is a result
  with `key` null, `defined` false and a reason.
- **FR-011**: The equivalence set MUST be: the 24 R6-004 songs (tests/fixtures/r6/main/songs), the 415 development
  passages of the MG-725 constructed theory fixtures (the R6-176 development split, key passages and contradiction
  cases included; each read without a chord map, and the 360 that declare a chord map read a second time with it), and
  the seven compositions of the frozen metric baseline; its golden record MUST be captured from the unchanged code
  before the module replaces the existing computation.
- **FR-012**: In `notes_only` mode the result MUST be byte-identical (serialised) for two compositions that differ
  only in their chord map.
- **FR-013**: No existing metric value, regression pin or golden may change; no pin file is re-versioned by this
  feature.
- **FR-014**: The module MUST be part of the Qt-free core, perform no I/O and make no network connection; it costs 0 USD
  and uses no provider.
- **FR-015**: docs/lab/engineering/rounds/round6/contracts/key-estimate.md MUST document the behaviour, options,
  defaults, profile tables with sources and status, the tie, runner-up and undefined-input rules, the legacy fields and
  which callers read them, the Bass-role rule and its file-format consequence (FR-007), the stored-order rule of the
  boost (FR-008), the major/minor-only output, the bit-exactness conditions (FR-020), and the differences from the
  frozen plain procedure (bass weight default 2.0, final root boost in `shipped`). It MUST also state that the module
  does not implement the Albrecht-Shanahan 2013 profile and, when MG-876 adds it, that a whole-passage procedure with
  that profile is not the AS 2013 first/last-eight-measures model.
- **FR-016**: Existing call sites keep the evidence variant they use on main (prompt adherence and structure adherence
  use "notes only" and keep reading the legacy key for defined input); the existing estimate's default stays
  `shipped`; new realised-key checks use `notes_only` and read `key`.
- **FR-017**: Results, test output and evidence contain only musical data, options and hashes: no credentials, no
  personal data, no absolute user paths in results.
- **FR-018** (independence rule B5, research red team, binding): the MG-728 reference must stay an independent oracle.
  Work on this feature (spec, plan, implementation, tests) MUST NOT open or read scripts/experiments/theory_reference/** (tests/r6/theory/reference/** before the MG-728 move) or MG-728's
  reading-decision and adjudication notes, and MUST NOT copy from them. MG-736 may use the reference only through its
  `check` command line as described in MG-728's contracts/reference-cli.md, and only as an external oracle in tests (a
  subprocess whose JSON output is compared, at `bass_weight` 1.0); no product code depends on it. The three named tests
  do not need it; any comparison with it is optional and reported as inter-implementation agreement, never as accuracy.
- **FR-019**: Structure adherence's `section.key_estimate` item MUST NOT pass when the section's notes-only estimate is
  undefined (`key` null): it fails with the reason "flat pitch-class distribution" (empty sections already report "no
  pitched notes"). For defined input the item keeps comparing the legacy key, so its results do not change.
- **FR-020**: Bit-exactness of the legacy fields holds for the windows-msvc-release and windows-msvc-core-release
  builds, which compile the core with /fp:precise (MSVC does not contract under it). A golden mismatch on another
  toolchain or floating-point mode is reported as a finding, never silently re-pinned.

### Key Entities

- **Key options**: mode, profile, input, bass_weight, final_root_boost (match is fixed to Pearson).
- **Key estimate result**: optional key (tonic pitch class, mode major/minor), score, runner-up and its score, margin,
  tied flag and tied keys, defined flag and reason, legacy key and score, and the metadata of the options used.
- **Profile set**: name, major and minor twelve-value tables (index 0 = tonic), source citation, provenance, status.
- **Equivalence golden record**: per composition of the equivalence set, the existing estimate's tonic, mode and score
  (exact bits) for both evidence variants.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the equivalence set (806 compositions: 24 songs + 415 development passages without chord map +
  360 with their chord map + 7 baseline compositions) gives bit-for-bit equal legacy fields in `shipped` and
  `notes_only` against the pre-change golden record (`core.r6_key_shipped_equivalence`).
- **SC-002**: 0 differences between `notes_only` results of every equivalence composition and each of its chord-map
  variants (`core.r6_key_notes_only_ignores_chords`).
- **SC-003**: 48 of 48 profile values (2 sets x 2 modes x 12) equal section 12.1; 6 of 6 worked-example runs (12a kk,
  12a temperley, 12b, 12c, 12d, augmented triad) give the stated key, runner-up and margin to 4 decimals; 100% of
  results carry the fields of FR-009; key null on 100% of empty and flat cases; 0 key-estimator copies outside the
  module (`core.r6_key_modes`).
- **SC-004**: The full Release suite and the core-release suite pass with 0 changed pins or goldens.
- **SC-005**: Evidence logs of the three named tests are written under .autonomy/evidence/MG-736/ (command, exit code,
  log sha256, revision).

## Assumptions

- The `kk` and `temperley` values are those of section 12.1 of the frozen theory definitions (agreed open
  implementations; the 1982 and 1999 tables themselves were not read).
- "Every existing golden" means the committed regression pins (tests/fixtures/regression), the frozen metric baseline
  (tests/fixtures/metrics/baseline_v1.txt) and the existing unit-test expectations of the key estimate; they stay green
  unchanged, and the new golden record covers the key estimate itself.
- No CLI or MCP command is added by this feature; the module is reached through the analyses that call it.
- The adherence instrument is off this feature's critical path (lead decision D4); FR-019 is its only change.

## Deferred to MG-876 (MG-736 red-team follow-up)

- Red-team #1 (B1, lead decision): the `as` profile (Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59) with
  Euclidean matching on sum-normalised vectors enters only after its values are checked against the 2013 paper's
  appendix; the contract will call it "a whole-passage procedure with the AS 2013 profile and Euclidean matching; not
  the AS 2013 first/last-eight-measures model".
- Red-team #5: the Euclidean hand values (variant 1, both vectors sum-normalised, square-root distance): 12a C major
  0.151609, F major 0.225799, C minor 0.257657; 12d G major 0.151609, C major 0.225799 (wrong rotation gives F major);
  12b A minor 0.179775, D minor 0.209518 (an unnormalised profile gives 0.179834). They become `core.r6_key_modes`
  cases when `as` enters, re-derived if the verified values differ from variant 1. The Pearson worked examples 12a,
  12b and 12d are tested here (US3-2).
- Switching the adherence items from the legacy key to the D7 `key` (would change adherence results on ties, so it
  needs its own regression decision).
