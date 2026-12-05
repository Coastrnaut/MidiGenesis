# Feature Specification: Single key-estimate module with shipped and notes-only modes

**Feature Branch**: `feat/mg-736-key-estimate`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-736 (R6-177), preamble S1. Single key-estimate module with shipped and notes-only modes."

**Ledger**: MG-736 (Round 6 research id R6-177, theme T29 music-theory checker validation; informs paper reasons C01-R4,
C01-R3, C13-R1, C03-R3 without moving any claim reason). Kind: build. Cost: offline, 0 USD.

**Dependencies**: MG-644 (R6-001 bootstrap), MG-725 (R6-176 frozen theory definitions and constructed fixtures, merged),
MG-728 (R6-178 reference theory checkers, in progress), MG-651 (R6-249), MG-652 (R6-250).

**Divergence note (pipelined spec phase, 2026-12-05)**: this branch was created from main at b993e8db and then merged
the in-progress predecessor MG-728 at its fixed plan and contracts commit b94d0e26 (branch
feat/mg-728-theory-checkers), so that MG-728's plan.md and contracts/reference-cli.md could be read. Only the spec
phase (specify through analyze) runs now; implementation waits until MG-728 is reported done, and the branch merges
main again before implementing. MG-728 is a clean-room Python reference and shares no file with this feature.

## Why

Today the product has one key estimate, used by the metrics and by the adherence instrument. It has two evidence
variants, but which one a caller used is not always stated, and one variant reads the declared chord map, so a
"realised key" check built on it would partly check the plan against itself (circular). Research needs one key
module whose chord-map dependence is an explicit, selectable mode, whose profile set is selectable and cited, and
whose two deviations from pure pitch-class counting (the bass weight and the final-chord-root boost) are documented
parameters that every result reports. Basis: Krumhansl & Kessler 1982 (doi:10.1037/0033-295X.89.4.334); Temperley
1999 (doi:10.2307/40285812); Albrecht & Shanahan 2013 (doi:10.1525/mp.2013.31.1.59); key procedure of the frozen theory
definitions (docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, section 12).

**Who**: people and agents using the MidiGenesis CLI and MCP tools (through the analyses that call the key module),
theory checkers and experiment runners in Round 6.

## Clarifications

### Session 2026-12-05

- Q: What is the default mode for existing callers? → A: Unchanged. Every existing call site keeps the evidence variant it
  uses on main: the adherence instrument (structure adherence) and the prompt-adherence key item keep calling the
  existing estimate's "notes only" variant directly; the existing estimate's default stays `shipped`; new realised-key
  checks use `notes_only` (FR-016).
- Q: Why keep the bass weight in `notes_only`? → A: It reads only notes and track roles, never the chord map; it is
  documented as a deviation from pure pitch-class counting, and E52 measures `bass_weight` 1.0 as an ablation (FR-007).
- Q: Where does the module live? → A: In the analysis module of the Qt-free core, next to the existing key estimate;
  theory checkers call it through its public header (FR-001, FR-014).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD (FR-014).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Shipped mode reproduces today's key estimate exactly (Priority: P1)

An experiment runner or any existing caller asks the key module for the `shipped` mode and gets exactly the key and
score that the product's existing key estimate gives today, so no existing metric, golden or adherence result moves.

**Why this priority**: the module replaces nothing unless it is provably the same; every Round 6 comparison relies on
historical results staying put.

**Independent Test**: `core.r6_key_shipped_equivalence` compares, for every composition of the equivalence set (see
FR-011), the result of the module in `shipped` mode and in `notes_only` mode with a golden record of the existing key
estimate captured before any code change; and confirms the existing estimate's two evidence variants still give the
recorded values.

**Acceptance Scenarios**:

1. **Given** the golden record of the existing key estimate (both evidence variants) captured before the change on the
   equivalence set, **When** the module runs in `shipped` mode with default options on every composition of that set,
   **Then** the tonic, mode and score are bit-for-bit equal to the recorded "notes and final chord" values.
2. **Given** the same golden record, **When** the module runs in `notes_only` mode with default options, **Then** the
   tonic, mode and score are bit-for-bit equal to the recorded "notes only" values.
3. **Given** the same golden record, **When** the existing key estimate is called after the change with either
   evidence variant, **Then** it still returns the recorded values bit-for-bit (it is now served by the module).
4. **Given** the existing regression pins and the frozen metric baseline, **When** the full Release test suite runs
   after the change, **Then** every existing metric value and golden is unchanged and no pin file is edited.
5. **Given** a composition with no pitched notes or with all twelve pitch classes at equal weight, **When** the module
   runs in `shipped` mode, **Then** it returns the same key and score as the existing estimate (C major, score 0) and
   additionally marks the result undefined with reason `empty` or `flat_distribution`.

---

### User Story 2 - Notes-only mode never reads the chord map (Priority: P1)

A theory checker estimating the realised key asks for `notes_only` mode and gets a result that depends on the notes
and track roles only, so changing the declared chord map can never change it.

**Why this priority**: this is the non-circularity the research needs (C01-R4, C03-R3).

**Independent Test**: `core.r6_key_notes_only_ignores_chords` runs the module on each composition of the equivalence
set and on chord-map variants of it (chord map removed, last chord root changed to every other pitch class, chord map
replaced by a different progression) and compares the serialised results.

**Acceptance Scenarios**:

1. **Given** a composition and a copy that differs only in its chord map, **When** the module runs in `notes_only`
   mode on both with the same options, **Then** the two results (key, score, runner-up, margin, ties and metadata) are
   byte-identical when serialised.
2. **Given** a composition whose last chord root differs from the estimated tonic, **When** the module runs in
   `shipped` mode on it and on a copy whose last chord root is changed, **Then** the boost is applied to the new root
   (the shipped result may change), demonstrating that only `shipped` reads the chord map.
3. **Given** a `notes_only` request with any `final_root_boost` value set, **When** the module runs, **Then** no boost
   is applied and the result metadata records `final_root_boost` as none and `final_root_boost_applied` false.

---

### User Story 3 - Selectable, cited profile sets and documented parameters (Priority: P2)

A researcher runs the key module with profile `kk`, `temperley` or `as`, with duration or onset-count weighting and
with `bass_weight` 2.0 or 1.0, and every result states exactly which options produced it.

**Why this priority**: needed for the E52 bass-weight ablation and the profile comparison, but the shipped default
already works without it.

**Independent Test**: `core.r6_key_modes` checks the twelve values per mode of each profile set against the values
entered in the key-estimate contract with their source, the worked examples 12a-12d of the frozen theory definitions,
the metadata of every result, option refusals, and that no second key estimator exists in the product sources.

**Acceptance Scenarios**:

1. **Given** each profile set (`kk`, `temperley`, `as`), **When** the test reads the module's profile tables,
   **Then** the major and minor values equal the values of the key-estimate contract table, which cites the published
   source of each set and its verification status.
2. **Given** worked examples 12a, 12b, 12c and 12d of the frozen theory definitions, **When** the module runs with
   `bass_weight` 1.0, `notes_only`, duration weighting and the named profile, **Then** the best key, its score and the
   runner-up equal the worked values to 4 decimals, and 12c reports `tied` with tied keys C major and C minor.
3. **Given** any request, **When** the module returns, **Then** the result metadata contains `mode`, `profile`,
   `profile_status`, `match`, `input`, `bass_weight`, `final_root_boost` and `final_root_boost_applied`.
4. **Given** `bass_weight` 1.0 instead of the default 2.0, **When** the module runs in either mode on a composition with
   a bass-role track, **Then** the bass track's notes count once, and metadata records 1.0.
5. **Given** a `bass_weight` that is not finite or not greater than 0, or a `final_root_boost` that is not finite or
   not greater than 0, **When** the module is asked to run, **Then** it refuses with a named error and computes no key.
6. **Given** the product source tree, **When** `core.r6_key_modes` scans it, **Then** key-profile values and the
   24-key scoring loop occur only in the key module (no second key estimator exists anywhere else).

---

### Edge Cases

- Empty passage (no pitched notes): key reported as today (C major, score 0; the same for every option combination),
  `defined` false, reason `empty`; this is a flagged result, not an error; a caller following the frozen theory definitions reads key null from `defined`.
- Flat distribution (all twelve weights equal, zero variance): `defined` false, reason `flat_distribution`.
- Ties: two scores within 1e-9 (absolute) of the best are tied; all tied keys are reported in order lowest tonic pitch
  class, major before minor, with `tied` true. The reported key stays the one today's estimate picks (first strictly
  better score in tonic order, major before minor), which is also the first of the tied list except in the
  sub-1e-9 case recorded in the contract.
- Chord map empty in `shipped` mode: no boost, `final_root_boost_applied` false (as today).
- Drum and other unpitched tracks never contribute (as today).
- `as` profile with Euclidean matching: the score is a distance (smaller is better); `shipped` and `notes_only` with the
  default `kk` profile always use Pearson.
- `as` values not verified against the 2013 paper: the result carries `profile_status` `unverified` and no result
  presents them as published (frozen theory definitions, section 12.1 GAP).

### Traceability (scenario to test and evidence)

| scenario | test | evidence |
|---|---|---|
| US1-1, US1-2, US1-3 | `core.r6_key_shipped_equivalence` | .autonomy/evidence/MG-736/core.r6_key_shipped_equivalence.log |
| US1-4 | existing suites unchanged: `core.metric_baseline`, `core.regression_library`, the full Release suite | .autonomy/evidence/MG-736/release-full.log |
| US1-5, US3-1..US3-6 | `core.r6_key_modes` | .autonomy/evidence/MG-736/core.r6_key_modes.log |
| US2-1, US2-2, US2-3 | `core.r6_key_notes_only_ignores_chords` | .autonomy/evidence/MG-736/core.r6_key_notes_only_ignores_chords.log |

Each evidence entry records the command, exit code, log sha256 and revision (SC-005).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST have exactly one key-estimate module; every key estimate in the product (metrics,
  adherence instrument, cadence and theory checks) MUST be computed by it.
- **FR-002**: The module MUST offer `mode` = `shipped` | `notes_only`. `shipped` MUST give bit-for-bit the result of the
  existing "notes and final chord" estimate; `notes_only` MUST give bit-for-bit the result of the existing "notes only"
  estimate, for default options.
- **FR-003**: The existing key estimate MUST keep its interface and results and MUST be served by the module's
  corresponding mode (no second copy of the computation).
- **FR-004**: The module MUST offer `profile` = `kk` (default) | `temperley` | `as`, each with major and minor values
  entered from the key-estimate contract, which cites the source of each set and its verification status
  (`agreed_implementations` for `kk` and `temperley`, `unverified` for `as` until checked against the 2013 paper).
- **FR-005**: The module MUST offer `match` per the frozen theory definitions: Pearson for `kk` and `temperley`,
  Euclidean distance on sum-normalised vectors for `as` (default per profile; a caller may choose explicitly).
- **FR-006**: The module MUST offer `input` = `duration` (default, as today) | `count` (one per note onset).
- **FR-007**: `bass_weight` MUST be a documented parameter, default 2.0 in both modes (as shipped), selectable (1.0 for
  the ablation); it reads the track role only, never the chord map.
- **FR-008**: `final_root_boost` MUST be a documented parameter, default 1.25, applied only in `shipped` mode to the
  pitch class of the root of the last chord of the chord map; it MUST never be applied in `notes_only`.
- **FR-009**: Every result MUST carry metadata: `mode`, `profile`, `profile_status`, `match`, `input`, `bass_weight`,
  `final_root_boost` (value, or none in `notes_only`), `final_root_boost_applied`, plus key, score, runner-up, margin,
  `tied`, tied keys, `defined` and `reason`, with field names matching section 12 of the frozen theory definitions.
- **FR-010**: Invalid options (non-finite or non-positive `bass_weight` or `final_root_boost`, unknown mode, profile,
  match or input) MUST be refused with a named error (`key.invalid_option`, `key.unknown_option`) and no estimate. The
  module is a library: it adds no process exit code and no CLI or MCP command, so the R6-061 exit-code table is
  unchanged. Undefined input (empty or flat) is not an error: it is a result flagged `defined` false with a reason.
- **FR-011**: The equivalence set MUST be: the 24 R6-004 songs (tests/fixtures/r6/main/songs), the 415 development
  passages of the MG-725 constructed theory fixtures (the R6-176 development split, key passages and contradiction
  cases included; each read without a chord map, and the 360 that declare a chord map read a second time with it), and
  the seven compositions of the frozen metric baseline; its golden record MUST be captured from
  the unchanged code before the module replaces the existing computation.
- **FR-012**: In `notes_only` mode the result MUST be byte-identical (serialised) for two compositions that differ
  only in their chord map.
- **FR-013**: No existing metric value, regression pin or golden may change; no pin file is re-versioned by this
  feature.
- **FR-014**: The module MUST be part of the Qt-free core, perform no I/O and make no network connection; it costs 0 USD
  and uses no provider.
- **FR-015**: The behaviour, parameters, defaults, profile tables with sources, tie and undefined-input rules and the
  known difference from the frozen theory definitions (bass weight default, reported key on sub-tolerance ties) MUST
  be documented in docs/lab/engineering/rounds/round6/contracts/key-estimate.md.
- **FR-016**: Existing call sites keep the variant they use on main (the structure-adherence and prompt-adherence key
  items call the "notes only" variant directly); the existing estimate's default stays `shipped`; new realised-key
  checks use `notes_only`.
- **FR-017**: Results, test output and evidence contain only musical data, options and hashes: no credentials, no
  personal data, no absolute user paths in results.
- **FR-018** (independence rule B5, research red team, binding): the MG-728 reference must stay an independent oracle.
  Work on this feature (spec, plan, implementation, tests) MUST NOT open or read tests/r6/theory/reference/** or MG-728's
  reading-decision notes, and MUST NOT copy from them. MG-736 may use the reference only through its `check` command
  line as described in MG-728's contracts/reference-cli.md, and only as an external oracle in tests (a subprocess whose
  JSON output is compared); no product code depends on it. The three named tests do not need it; any comparison with
  it is optional and reported as inter-implementation agreement, never as accuracy.

### Key Entities

- **Key options**: mode, profile, match, input, bass_weight, final_root_boost.
- **Key estimate result**: key (tonic pitch class, mode), score, runner-up and its score, margin, tied flag and tied
  keys, defined flag and reason, and the metadata of the options used.
- **Profile set**: name, major and minor twelve-value tables (index 0 = tonic), source citation, verification status.
- **Equivalence golden record**: per composition of the equivalence set, the existing estimate's tonic, mode and score
  (exact bits) for both evidence variants.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the equivalence set (806 compositions: 24 songs + 415 development passages without chord map +
  360 with their chord map + 7 baseline compositions) gives
  bit-for-bit equal `shipped` and `notes_only` results against the pre-change golden record
  (`core.r6_key_shipped_equivalence`).
- **SC-002**: 0 differences between `notes_only` results of every equivalence composition and each of its chord-map
  variants (`core.r6_key_notes_only_ignores_chords`).
- **SC-003**: 72 of 72 profile values (3 sets x 2 modes x 12) equal the contract table; 4 of 4 worked examples
  reproduced to 4 decimals; 100% of results carry the metadata fields; 0 key-estimator copies outside the module
  (`core.r6_key_modes`).
- **SC-004**: The full Release suite and the core-release suite pass with 0 changed pins or goldens.
- **SC-005**: Evidence logs of the three named tests are written under .autonomy/evidence/MG-736/ (command, exit code,
  log sha256, revision).

## Assumptions

- The `kk` and `temperley` values are those of section 12.1 of the frozen theory definitions (agreed open
  implementations; the 1982 and 1999 tables themselves were not read). The `as` values are that section's variant 1,
  flagged `unverified`; implementation verifies them only from material already in the repository (an agent makes no
  outbound connection); if they cannot be verified, the GAP is carried in the contract and in every `as` result, and
  verification against the 2013 paper is handed to research (a later MG id changes the status).
- "Every existing golden" means the committed regression pins (tests/fixtures/regression), the frozen metric baseline
  (tests/fixtures/metrics/baseline_v1.txt) and the existing unit-test expectations of the key estimate; they stay green
  unchanged, and the new golden record covers the key estimate itself.
- No CLI or MCP command is added by this feature; the module is reached through the analyses that call it.
- The adherence instrument is off this feature's critical path (lead decision D4).
