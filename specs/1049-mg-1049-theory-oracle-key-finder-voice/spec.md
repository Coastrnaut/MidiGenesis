# Feature Specification: Independent theory oracle, part a: key finder, voice leading, spacing and cadence (MG-1049, F34-a)

**Feature Branch**: `round8/mg-1047-1050-oracles` (group G12 agent, plan group G11; spec folder
`specs/1049-mg-1049-theory-oracle-key-finder-voice`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze now; implement after MG-1047 is done in this branch)

**Input**: User description: "MG-1049 (Round 8 F34-a): independent native theory oracle, part a. Acceptance
R8F34-AC01 key finder (hand tonal and ambiguous note sets; metadata trap and modal ambiguity), AC02 voice leading
(parallel/hidden/crossing; planted wrong interval), AC03 spacing (scoped flag; intentional style not blanket error),
AC04 cadence (versioned class; ambiguous case not invented). A separate oracle program ported from the clean-room
Python theory reference without reading the product theory code; tables re-transcribed from the frozen definitions;
same command and result format; hand goldens, planted mutations, guard extension."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` MG-1049 (Dependency MG-1047; files
`tests/oracles/theory/**`; shared file order S18 after MG-1047 and MG-1048; soft MG-1054 finding vocabulary). Master
plan: R8F34 and the F34 acceptance references (section 6). Research rules R1-R7: `docs/lab/round8/oracle-independence.md`.
The F34 planning note (round8/plan-g3-f19, `docs/lab/engineering/rounds/round8/planning/F34-native-theory-oracle.md`)
is folded into this spec and the plan; it is not copied anywhere permanent.

## Background

The product's theory checkers (voice leading, spacing, range, tendency tones, cadences) and its key estimator are
checked today against an independent Python reference (`scripts/experiments/theory_reference/theory_reference.py`),
written clean-room from the frozen theory definitions
(`docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, version 2 and amendments A1 and A2) under a
recorded protocol (`theory-reference-protocol.md`). Round 8 moves every oracle to native code. The plan allows this
oracle to be a port of that independent reference, as long as the port's author never reads the product's theory
code, re-transcribes the tables from the definitions, keeps the same command and result format so consumers switch by
command only, and anchors it with hand goldens and planted mutations.

This feature delivers the native oracle program with all nine rules and the key procedure (definitions versions 1 and
2), the native protocol file, hand goldens for the four acceptance areas and planted mutations. Byte parity with the
Python reference on the committed theory manifests and the E51/E52 consumer boundary are MG-1050. The Python
reference stays as the parity oracle (owner rule "Round 8 all C++"; it is removed only by F35 after research approves).

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead decision under the owner's standing rule),
for research's R7 review before implement.

- Q: Where do the key profile values come from, given the 1982 and 1999 tables were never read? → A: (superseded by
  the research protocol review answer below) From the frozen definitions table, as a known shared derivation.
- Q: In the metadata-trap case, which rules use the declared key? → A: Only the tonal rules (leading tone, seventh,
  cadence) take the declared key as input, as the definitions say; `key.estimate` never reads it. The golden asserts
  both: the estimate is E major and the tonal findings name the declared key D minor in their evidence (US1 #4).
- Q: How are the expected scores of new key goldens (metadata trap, dorian) obtained without running either oracle?
  → A: By hand arithmetic written in the golden's working (pitch-class counts, means, the Pearson sums) to 4 decimals,
  compared at absolute 0.00005; the key and runner-up identity are compared exactly (FR-008).
- Q: Does a golden compare the whole result JSON or selected fields? → A: Selected fields plus explicit "no finding
  for rule X" assertions; whole-document byte equality is MG-1050's parity against the Python reference (FR-008).
- Q: How are the mutation switches exposed? → A: As a test-only `--plant <name>` option (interval, rotation,
  voice-order, cadence-order) that the contract check uses; it is not part of the consumer command contract and
  consumers never pass it (FR-009).

### Session 2026-12-09 (research protocol review 2026-12-09 via PM)

- Q: How are the key profiles sourced and disclosed? → A: Research ruling option (c), shared derivation disclosed: the
  values are typed by hand from `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md`, heading
  "12.1 Profiles" (the same table is numbered 10.1 in `docs/lab/eng-support/theory-definitions/definitions.md`; both
  are cited by file and heading). PROTOCOL.md states that the product shares this table (src/analysis/key_estimate.cpp
  lines 17-21, location as reported by research; the body is not read) and the Python reference holds it too, so the
  oracle checks rotation, correlation, ties and argmax independently, not the profile values. The source comment
  beside the tables is research's text (r8-key-profile-sources.md §4): cross-checked digit by digit against music21,
  Essentia and partitura (48/48 values equal), with Krumhansl 1990 p. 30 and Temperley 2007 Table 6.1 p. 86 as the
  primary locators, not read (FR-005, FR-006).
- Q: Is the oracle's key method an R2 "different method"? → A: No; an explicit R2 exception for `key.estimate` is
  recorded for research's ruling: the oracle uses the same Krumhansl-Schmuckler Pearson procedure, mitigated by the
  worked examples 12a-12d as goldens and the planted wrong-rotation switch (FR-006, FR-009).
- Q: Why is the `as` profile not ported? → A: (research interim ruling, corrected reason) "retired from the oracle
  scope; no primary claim uses it; port with the G21d values if one ever does". It is not unverified: g21d-key-profile.md
  §3 verified it against two independent reproductions; its one consumer is E52's `notes_only_as` arm, which moves no
  claim (FR-005).
- Q: Which product theory behaviour has no oracle, and how are divergences ruled? → A: (T4, T5) PROTOCOL.md carries a
  "Not in the oracle" table: product key parameters `bass_weight` and `final_root_boost` (the oracle runs the plain
  procedure), the chord labeller, and the retired `as` profile, each with a reason; and the Divergence section shared
  with the stats oracle (classes product defect, oracle defect, spec ambiguity; engineering proposes; research rules;
  dated deviation for an oracle defect; no silent edit; no widening) (FR-013).
- Q: Which shared inputs and guard limits does the protocol declare? → A: (T6, T7, interim item 4) The development
  passages come from the product fixture generator (known shared input; the hand goldens are the independent anchor);
  the shared-constant guard cannot see profile tables (at most 3 significant digits, and the oracle must equal them);
  the oracle target uses no product compile definitions, forced includes or product include directories and reads no
  product data files beyond the notes files named on its command line (FR-013, FR-014).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The key finder gives the expected key, or says it is ambiguous (Priority: P1)

A theory reviewer gives the oracle hand-built note sets: clearly tonal passages, a passage whose declared key metadata
contradicts its notes, a modal (dorian) passage and passages with tied or undefined profiles. The oracle reports the
key the definitions' procedure gives, with its score and margin, and reports ties and undefined input instead of
inventing a key.

**Why this priority**: R8F34-AC01. Key estimation feeds the leading-tone, seventh and cadence rules and experiment E52.

**Independent Test**: Run the theory contract check (CTest `oracle.theory_contract`): every key golden matches.

**Acceptance Scenarios**:

1. **Given** the definitions' worked examples 12a (C major scale) and 12d (G major scale), **When** the oracle
   estimates the key with the `kk` profile, **Then** it reports C major and G major with r = 0.9061 and runner-up
   0.7142 (at the definitions' 4-decimal rounding), and the G case fails if the profile is rotated the wrong way.
2. **Given** worked example 12c (only pitch class C), **When** the oracle uses `temperley`, **Then** it reports C major
   with `tied: true` and the tied keys C major and C minor.
3. **Given** an empty passage or one where every pitch class sounds equally, **When** the oracle estimates the key,
   **Then** it reports `key: null` with reason `empty` or `flat_distribution`.
4. **Given** a passage whose notes are an E major scale but whose declared key says D minor (metadata trap), **When**
   the oracle estimates the key, **Then** the estimate is E major: the declared key is not used by the key finder.
5. **Given** a D dorian passage (D E F G A B C over D), **When** the oracle estimates the key, **Then** it reports the
   key the procedure ranks first together with the runner-up and margin as written in the golden, and the golden's
   acceptable set marks the passage as modal-ambiguous; the oracle never adds a "dorian" class the definitions do not
   have.

---

### User Story 2 - Voice-leading rules classify real intervals (Priority: P1)

A reviewer gives the oracle two-voice and four-voice passages with parallel fifths, parallel octaves, oblique and
contrary motion, hidden outer fifths and octaves, and voice crossings, and checks the findings (rule, tick, voices,
subtype, severity) against hand-written expectations. A planted interval error must make a golden fail.

**Why this priority**: R8F34-AC02.

**Independent Test**: `oracle.theory_contract` voice goldens match; the planted interval mutation fails at least one.

**Acceptance Scenarios**:

1. **Given** two voices moving C4/F3 -> D4/G3 (similar motion, fifth to fifth), **When** the oracle checks, **Then** it
   reports one `vl.parallel_fifths` finding at the second onset for voices (U, L).
2. **Given** the same upper line over a held lower note (oblique motion), **When** the oracle checks, **Then** no
   parallel finding is reported.
3. **Given** parallel octaves, a hidden fifth in the outer voices approached by similar motion with a leap in the
   upper voice, and a crossing where the lower voice rises above the upper, **When** the oracle checks, **Then** it
   reports `vl.parallel_octaves_unisons`, `vl.hidden_outer` and `vl.voice_crossing` with the voices and ticks of the
   golden.
4. **Given** the oracle run with the planted interval mutation (interval class computed off by one semitone), **When**
   the contract check compares with the goldens, **Then** at least one voice-leading golden fails and the check
   reports the mutation as caught.

---

### User Story 3 - Spacing is flagged only where the definitions say, and style is not a blanket error (Priority: P2)

A reviewer checks that the spacing rule flags only adjacent upper pairs wider than an octave, exempts the bass pair,
does not apply to two-voice passages, and under definitions version 2 lowers pop melody-to-chord spacing to `info`
instead of treating an intentional texture as an error.

**Why this priority**: R8F34-AC03.

**Independent Test**: `oracle.theory_contract` spacing goldens match.

**Acceptance Scenarios**:

1. **Given** worked example 7a (S-A 16 semitones), **When** the oracle checks, **Then** it reports `vl.spacing_upper`
   at 1:1 for (S, A), severity warning.
2. **Given** worked examples 7b (exactly 12) and 7c (wide tenor-bass), **When** the oracle checks, **Then** no spacing
   finding is reported.
3. **Given** a two-voice passage, **When** the oracle checks, **Then** `vl.spacing_upper` is listed as not applicable
   with reason `no_upper_pair`.
4. **Given** a pop passage (voices M, C1, ...) with M-C1 wider than an octave, **When** the oracle checks under
   definitions version 2, **Then** the spacing finding has severity `info`, while the same chorale spacing stays
   `warning`.

---

### User Story 4 - Cadences get a versioned class, and ambiguous cases are not invented (Priority: P2)

A reviewer checks cadence classification at phrase ends: perfect and imperfect authentic, deceptive, plagal, half and
"none" with its reason, under definitions versions 1 and 2. A phrase end that touches an unknown chord, a passage
without a chord map, key or phrase end yields a not-applicable record, never a guessed class.

**Why this priority**: R8F34-AC04.

**Independent Test**: `oracle.theory_contract` cadence goldens match for both definition versions.

**Acceptance Scenarios**:

1. **Given** V -> I in root position with the tonic on top at a phrase end, **When** the oracle checks, **Then** it
   reports `cad.type` subtype PAC with the definitions version in the result.
2. **Given** V -> I with the third on top, and V -> vi, **When** the oracle checks, **Then** it reports IAC with
   `iac_reason` `soprano_not_tonic`, and DC.
3. **Given** a phrase end whose final span is an applied chord (V/V), **When** the oracle checks, **Then** `cad.type`
   is not applicable with reason `unknown_chord` and no cadence class is reported.
4. **Given** a passage without a chord map, without a key, or without phrase ends, **When** the oracle checks,
   **Then** the not-applicable reasons are `no_chord_map`, `no_key` and `no_phrase_end` respectively.
5. **Given** the same cadence passage under definitions 1 and 2, **When** the oracle checks, **Then** each result
   names its definitions hash and version, and any class difference between the versions is the one the golden states.

---

### Edge Cases

- A note list that is not `mg.theory.notes/1` (missing voices, overlapping notes in one voice, negative duration):
  exit code 5 naming the field, as the Python reference.
- `--performed` without `--definitions 2`: usage error, exit 2.
- Profile `as` (retired from the oracle scope, no primary claim uses it): refused with exit 2 and a message naming
  the retirement reason (see FR-005).
- A file that cannot be read: exit 3; a file that is not JSON: exit 5 (the Python reference's mapping, kept so
  consumers see the same codes).
- An unknown rule outcome or a bug: exit 1 with `internal error`, never a verdict.

### Acceptance-to-test map

| Acceptance | Test (CTest) | Golden kinds |
|---|---|---|
| R8F34-AC01 key finder | `oracle.theory_contract` | 12a, 12c, 12d, empty/flat, metadata trap, dorian; rotation mutation |
| R8F34-AC02 voice leading | `oracle.theory_contract` | parallel fifths/octaves, oblique, contrary, hidden outer, crossing; interval and voice-order mutations |
| R8F34-AC03 spacing | `oracle.theory_contract` | 7a, 7b, 7c, two-voice not applicable, pop version 2 info |
| R8F34-AC04 cadence | `oracle.theory_contract` | PAC, IAC with reason, DC, PC, HC, unknown chord, missing inputs; both versions; cadence-order mutation |
| Independence (R1, R5, R7) | `governance.oracle_independence` | theory strict folder clean; planted theory header-name case |

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A separate theory oracle program (`mg_oracle_theory`) MUST exist under `tests/oracles/theory/`, built
  from standard-library-only sources (plus the oracle family's own JSON reader) registered through the existing oracle
  target function, linking no product target and including no product header.
- **FR-002**: Its command MUST be `mg_oracle_theory check NOTES.json [--profile kk|temperley] [--definitions 1|2]
  [--performed]`, print one `mg.theory.reference_result/1` object as compact JSON with sorted keys and a final newline,
  and use exit codes 0 ok, 1 internal error, 2 usage, 3 input/output, 5 validation, the same as the Python reference.
- **FR-003**: It MUST implement, for definitions versions 1 and 2 (with amendments A1 and A2), the rules
  `vl.parallel_fifths`, `vl.parallel_octaves_unisons`, `vl.hidden_outer`, `vl.voice_crossing`, `vl.spacing_upper`,
  `vl.range`, `vl.unresolved_leading_tone`, `vl.unresolved_seventh`, `vl.dim_to_perfect_fifth` (version 2 only),
  `cad.type` and `key.estimate`, with the not-applicable records and the version 2 bookkeeping (definitions hash,
  `sep/1` marks, pop severities, `pre/1` and diagnostics).
- **FR-004**: The port MUST be written from the Python reference and the definitions only; its author MUST NOT read
  `src/theory/**`, `src/analysis/key_estimate.cpp`, `include/midigenesis/theory/**`,
  `include/midigenesis/analysis/key_estimate.h` or `src/cli/studio_theory.cpp` (rule R1, plan "without reading
  src/theory"). Each function cites the definitions section it implements.
- **FR-005**: Tables (roman vocabulary, dominant and tonic sets, key profiles `kk` and `temperley`, range profiles,
  tie tolerance 1e-9, bar and beat ticks) MUST be typed by hand from the definitions text, cited by file and heading
  (round6 contract `theory-definitions.md` sections 2, "12.1 Profiles", 12.3; the eng-support copy numbers the
  profiles 10.1). Shared derivation, disclosed (research protocol review option c): the author has seen the same
  table in the Python reference it ports (FR-004), and the product holds the same table; the check on the values is
  a value-by-value comparison with the definitions plus research's external cross-check (music21, Essentia,
  partitura, 48/48), whose comment text sits beside the tables. Profile `as` is not ported: "retired from the oracle
  scope; no primary claim uses it; port with the G21d values if one ever does" (its one consumer, E52's
  `notes_only_as` arm, moves no claim); the oracle refuses it with exit 2 and that reason.
- **FR-006**: A native protocol file (`tests/oracles/theory/PROTOCOL.md`) MUST record the author, date, sources read
  (the Python reference, the definitions files and amendments, the fixture contract, the reference protocol), files not
  read (FR-004 list), the R2 case per rule (port of an independent reference; for `key.estimate` an explicit R2
  exception: same Krumhansl-Schmuckler Pearson procedure, mitigated by worked examples 12a-12d and the planted
  rotation switch), and the known shared derivations (one definitions text for product and oracle; the profile table
  shared with the product and the Python reference, the oracle checking rotation, correlation, ties and argmax but not
  the values; profiles from open implementations, primary tables not read; development passages from the product
  fixture generator).
- **FR-007**: Hand goldens (`tests/oracles/theory/contract/`) MUST cover: AC01 at least 6 key cases (12a, 12c, 12d, an
  empty or flat case, the metadata trap, the dorian case); AC02 at least 6 voice cases (parallel fifths, parallel
  octaves, oblique no-finding, contrary no-finding, hidden outer, crossing); AC03 at least 5 spacing cases (7a, 7b,
  7c, two-voice not applicable, pop version 2 info); AC04 at least 7 cadence cases (PAC, IAC with reason, DC, PC,
  HC, unknown chord not applicable, no chord map / no key / no phrase end) under both definition versions where the
  versions differ. Each golden gives the notes file and the expected fields written by hand before the oracle code
  exists, with the working or the definitions worked-example number.
- **FR-008**: A golden compares the fields it lists (rule, tick, voices, subtype, severity, selected evidence values,
  not-applicable reasons, key, tied, scores) exactly, except key scores and margins that the definitions give to 4
  decimals or that the golden's hand working gives to 4 decimals, compared at absolute 0.00005; it also asserts which
  rules have NO finding where the golden says so. Whole-document byte equality is MG-1050's parity check.
- **FR-009**: The oracle MUST have planted mutation switches (a test-only `--plant <name>` option, outside the
  consumer command contract) used only by the contract check: interval class off by
  one semitone, profile rotated the wrong way, ordinal voice order recomputed from pitch, and cadence rows checked out
  of order; with each switch on at least one golden MUST fail, with all off every golden passes.
- **FR-010**: Planted wrong expectations (one field changed, at least one per acceptance area) MUST be rejected by
  the check.
- **FR-011**: The independence guard MUST treat `tests/oracles/theory` as a strict folder (MG-1047 rules: header
  names, shared constants, protocol file) and add the product theory header names (`checkers.h`,
  `checkers_cadence_v2.h`, `checkers_harmony.h`, `fixtures.h`, `preprocess_v2.h`, `theory.h`, `key_estimate.h`) to the
  forbidden header names, with the product theory files (`src/theory/**`, `src/analysis/key_estimate.cpp`) as the
  shared-constant comparison set for this folder; one planted case (a strict planted folder including
  `key_estimate.h` from a local stub) proves the new names fire.
- **FR-013**: PROTOCOL.md MUST also carry (research protocol review T4, T5, T7) a "Not in the oracle" table with one
  row and reason per product theory function not covered (at least `bass_weight`, `final_root_boost`, the chord
  labeller, the retired `as` profile), the Divergence section (FR-019 of MG-1047), and the note that the
  shared-constant guard cannot see the profile tables.
- **FR-014**: The oracle's sources and target MUST use no product compile definitions, forced includes or product
  include directories and read only the files named on its command line (research interim criteria note).
- **FR-012**: No file under `src/`, `include/`, `scripts/experiments/` (including the Python reference and its tests)
  changes, and the committed theory fixtures under `tests/r6/theory/` are not edited.

### Key Entities

- **Note list**: `mg.theory.notes/1` input (voices with name, range, notes; optional key, chord map, phrase ends).
- **Reference result**: `mg.theory.reference_result/1` output (findings, not_applicable, profile, definitions hash,
  version 2 fields).
- **Golden**: notes file, definitions version, profile, expected fields and absent rules, working or worked-example
  number.
- **Mutation switch**: a named planted defect and the goldens it must break.
- **Protocol file**: authorship, sources read, files not read, R2 case per rule, shared derivations.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of at least 24 hand goldens match (key 6, voice 6, spacing 5, cadence 7).
- **SC-002**: Each of the 4 mutation switches breaks at least one golden (4/4 caught); 100% of planted wrong
  expectations are rejected.
- **SC-003**: The independence test stays clean on the real list and detects every planted case including the new
  theory header-name case.
- **SC-004**: No product file, Python reference file or committed theory fixture changes (diff check).
- **SC-005**: The contract test finishes within its 300-second test timeout; no timing measurement is taken.

## Assumptions

- MG-1047 lands the strict-folder guard rules and MG-1048 its own guard changes first (S18 order); this feature only
  appends the theory names and folder.
- MG-1054 (finding vocabulary of the product) is a soft predecessor: the oracle keeps the definitions' rule ids and
  field names, which the Python reference already uses; a later product vocabulary change does not change the oracle.
- Research's oracle-independence criteria note is provisional (oracle-independence-criteria.md on research/paper); R1-R7
  apply. Research ruled on the shared definitions text and profiles (option c, protocol review 2026-12-09) and on the
  fixture generator (known shared input, T6); the primary-table read and a second PROTOCOL.md review stay open.
- Implementation starts after MG-1047 is done in this branch (lead brief). Builds and tests only through the token
  wrappers, below normal, `-j 8`.
