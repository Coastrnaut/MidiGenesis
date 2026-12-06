# Feature Specification: Theory definitions and label follow-up (version 2)

**Feature Branch**: `feat/mg-736-874-theory-impl` (group branch)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-874: theory definitions and label follow-up (MG-725 red-team deferrals). Item (1)
names the not-applicable reason no_upper_pair in the definitions text, as a new definitions version (frozen MG-725
definitions and fixtures never edited); carry the deferrals from MG-725 (dispositions section "MG-874 scope", items
1-8), MG-742 (B1 worked-example label content, M4 held/prepared tendency-tone ambiguity incl. P-RD1), MG-753 (M5
hn.cadence double listing, m1 cd.pac_appoggiatura naming, m3a we-10c chord-map bass) and MG-728 B4 label content."

**Ledger**: MG-874 (Round 6 follow-up, amendment window 2026-12-05; engineering only, no research id). Kind: definitions
and fixtures. Cost: offline, 0 USD. Predecessors: MG-725, MG-728, MG-651, MG-652 (all on main).

## Why

The frozen MG-725 theory definitions (`theory-definitions.md`, version 1) and their development fixtures are the shared
ground truth of the reference checker (MG-728) and the product checkers (MG-736, MG-742, MG-753). Their red teams left
items that change rule text or label content. A frozen file is never edited, so these items need a second, versioned
definitions file and a second fixture set that carry every deferred item with a change-log entry, so that later
checker work and the experiments (E51, E52) can cite one stable version 2 while version 1 stays byte-identical.

**Who**: the engineering features that implement the version 2 rules later (product and reference checkers), the
experiment runners that score checkers on fixtures, and the research red team that verifies each deferred finding.

## Terms

- **Version 1**: the frozen MG-725 definitions file and the development fixture set with its manifest
  (`tests/r6/theory/fixtures/`).
- **Version 2**: the new definitions file and fixture set of this feature. Version 2 is version 1 plus the numbered
  changes of its change log; where version 2 says nothing, version 1 applies.
- **Deferred item**: a red-team finding or part of one that MG-725, MG-728, MG-742 or MG-753 routed to MG-874.
- **Label content**: the `expected`, `expected_absent` and `rules_not_applicable` fields of a fixture label.
- **Worked example** (`we-*`) and **hard negative** (`hn.*`) labels: the 31 worked-example and 108 hard-negative labels
  of the version 1 development split.
- **Checker family of a worked example**: the rules of the definitions section it illustrates, which is the number in its
  id (`we-<section><letter>`): sections 3-10 the eight `vl.*` rules, section 11 `cad.type`, section 12 `key.estimate`.
- **Located rules**: the nine rules of version 1 that report located findings (the eight `vl.*` rules and `cad.type`).

## Clarifications

### Session 2026-12-05

- Q: Edit version 1 or add a version? -> A: Add. Version 1 files stay byte-identical; version 2 is a new definitions
  file that states its base (version 1 sha256) and its changes, plus a new fixture set with its own manifest.
- Q: Must the product checkers implement the version 2 rules in this feature? -> A: No. This feature fixes the text,
  labels and fixtures; implementing the new rules in the reference and product checkers is later work (each a new MG
  id), recorded in the change log as "implementation: pending".
- Q: Provider or network use? -> A: None. Offline, 0 USD.
- Q: Which voice pairs does the new rule `vl.dim_to_perfect_fifth` check? -> A: Every pair, like
  `vl.parallel_fifths` (recommended; the outer-pair-only reading is a later version if research asks). Applied in FR-013.
- Q: Do the 108 hard-negative labels also get `rules_not_applicable` recomputed? -> A: No: they keep their version 1
  `rules_not_applicable` (already filled by construction); only the double listing is removed. Applied in FR-004.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Version 2 definitions carry every deferred item (Priority: P1)

A checker author or red-team reviewer opens the version 2 definitions and finds, for every deferred item, one change-log
entry with its source finding, the rule text it adds or changes, and the fixtures that pin it.

**Why this priority**: this is the feature's purpose; nothing downstream can cite version 2 without it.

**Independent Test**: CTest `governance.r6_theory_definitions_v2`.

**Acceptance Scenarios**:

1. **Given** version 2, **When** the check runs, **Then** version 1 definitions and the version 1 manifest are
   byte-identical to their recorded sha256 values and version 2 records the version 1 sha256 as its base.
2. **Given** version 2, **When** the check reads its change log, **Then** there is one entry per deferred item (C1-C13
   of the change table below), each naming its source finding and the version 2 section that holds it.
3. **Given** version 2, **When** a reader looks up the not-applicable reasons, **Then** the text names each rule-level
   reason with its rule and condition, including `no_upper_pair` (`vl.spacing_upper` on a passage with fewer than three
   voices).
4. **Given** the MG-725 dispositions table, **When** the check reads it, **Then** every finding deferred to MG-874 has a
   disposition row that cites the version 2 file and section.
5. **Given** a mutated copy of version 2 (one changed byte, a removed change-log entry, `no_upper_pair` removed),
   **When** the self-test runs, **Then** each mutation is reported.

### User Story 2 - Version 2 labels make the shared scoring rule meaningful (Priority: P1)

An experiment runner scores a checker on worked examples and hard negatives by the shared exact-multiset rule (MG-728
contracts/reference-cli.md) and needs every label to say what must and must not be found.

**Why this priority**: with empty `expected_absent` on worked examples, the scoring of negatives is vacuous (MG-742 B1,
MG-728 B4); a rule listed in both lists (12 `hn.cadence_*` labels) is ambiguous (MG-753 M5).

**Independent Test**: CTest `core.r6_theory_fixtures_v2_load` plus `governance.r6_theory_definitions_v2`.

**Acceptance Scenarios**:

1. **Given** every version 2 worked-example and hard-negative label, **When** it is loaded, **Then** it has a non-empty
   `expected` or `expected_absent` and no rule appears in both.
2. **Given** a worked example, **When** its version 2 label is read, **Then** `expected_absent` lists every rule of its
   checker family without an `expected` entry, and `rules_not_applicable` lists each rule-level reason that applies to
   the passage (C2).
3. **Given** `we-10c`, **When** its version 2 notes file is read, **Then** each chord span's `bass_pc` is the pitch class
   the lowest voice sounds at the span onset (C3).
4. **Given** the two `cd.pac_appoggiatura` passages, **When** their version 2 labels are read, **Then** they carry the
   accurate case name `cd.pac_chord_tone_top`, and a new passage `cd.pac_appoggiatura_nct` plants a real non-chord tone
   over the final chord (C4).
5. **Given** the version 2 fixture set, **When** the check regenerates it, **Then** every committed file is byte-identical
   to the regeneration and to its manifest sha256.

### User Story 3 - New fixtures pin the new and clarified rules (Priority: P2)

A checker author implementing a version 2 rule finds constructed passages, with labels, for each new or clarified rule.

**Independent Test**: `core.r6_theory_fixtures_v2_load` (every new passage loads in the shared notes format, its label
names only version 2 rules, and each change-log entry that names fixtures has them).

**Acceptance Scenarios**:

1. **Given** the change log, **When** an entry names fixtures, **Then** each named fixture exists in the version 2 set
   with a notes file and a label whose `definitions_version` is 2.
2. **Given** the new passages, **When** they are loaded as notes, **Then** each is valid input (PPQ 480, 4/4, voices
   monophonic and sorted, chord spans sorted, phrase ends at chord-span onsets).

### Edge Cases

- A worked example whose family rule is not applicable (two voices for spacing, no chord map for the tendency rules):
  the rule is in `rules_not_applicable` and also in `expected_absent` (it has no findings either way).
- `key.estimate` worked examples are scored by definitions section 12, not by `expected_absent`; their family is
  `key.estimate` only.
- The test split of version 1 is sealed (holdout); version 2 never reads, copies or regenerates it.
- A version 2 rule that changes a version 1 verdict on a version 1 passage (for example the held leading tone) is
  labelled in the version 2 label of that passage only when the passage is one of the 139 relabelled ones; other
  version 1 rule passages are not relabelled (stated in the change log).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (versioning): The feature MUST add a version 2 definitions file beside version 1 and MUST NOT change any
  byte of version 1 definitions, the version 1 fixture files or the version 1 manifest.
- **FR-002** (base and change log): Version 2 MUST record the version 1 sha256 as its base and hold a change log with
  one entry per deferred item: id (C1-C13), source finding, version 2 section, fixtures, implementation status.
- **FR-003** (not-applicable vocabulary, C1): Version 2 MUST state the rule-level not-applicable reasons and their
  conditions: `no_upper_pair` (`vl.spacing_upper`, fewer than three voices), `no_chord_map` (`vl.unresolved_leading_tone`,
  `vl.unresolved_seventh`, `cad.type`), `no_key` (the tendency rules and `cad.type`), `no_phrase_end` (`cad.type`); and
  the location-level reason `unknown_chord`. A label's `rules_not_applicable` maps each located rule that is not
  applicable to one reason; when several apply, the first in the order `no_upper_pair`, `no_chord_map`, `no_key`,
  `no_phrase_end` is recorded (the order version 1 labels already follow).
- **FR-004** (label content, C2; MG-742 B1, MG-728 B4, MG-753 M5): version 2 labels of the 31 worked examples get
  `expected_absent` = their checker family minus the rules in `expected`, and `rules_not_applicable` per FR-003 over the
  located rules; the 108
  hard-negative labels drop every rule from `expected_absent` that is also in `expected` and keep their
  version 1 `rules_not_applicable`.
- **FR-005** (we-10c bass, C3; MG-753 m3a, MG-728 M2): the version 2 `we-10c` notes file sets each chord's `bass_pc` to
  the sounding bass pitch class at the span onset.
- **FR-006** (fixture naming, C4; MG-753 m1): the version 2 labels of the two `cd.pac_appoggiatura` passages carry
  `case_v2: "cd.pac_chord_tone_top"`; a new passage `cd.pac_appoggiatura_nct` plants a non-chord tone over the final
  chord that resolves inside the final span (PAC by the top reading).
- **FR-007** (held or prepared tendency tones, C5; MG-742 M4, P-RD1): version 2 MUST state one rule: the note checked
  for `vl.unresolved_leading_tone` and `vl.unresolved_seventh` is the voice's note sounding at tc - 1, whatever its
  onset (a tied or prepared tendency tone is checked); fixtures `lt.tied_into_i` (positive), `sv.prepared_unresolved`
  (positive) and `sv.prepared_resolved` (negative).
- **FR-008** (voice crossing persistence, C6; MG-725 finding 4): a crossing run is a finding when it has at least two
  inverted onsets (D1) or the inversion lasts at least one beat (PPQ ticks, 480 at the fixture PPQ); evidence `persistence_ticks`; fixture pair
  `vc.crossed_whole` and `vc.crossed_restruck`, both positive with the same label content.
- **FR-009** (pop texture, C7; finding 10): a declared voice-separation step `sep/1` for polyphonic pad tracks (at each
  onset the sounding notes of the track are ranked by pitch, highest first, and rank k is line k) recorded as
  `separation: "sep/1"` in every finding on separated lines; on pop passages spacing, crossing and the leading-tone rule
  apply to C1-C3 as verdicts and to M-C1 with severity info. C7 adds no passage of its own: `pf.crossed_pop` (C10) is a pop
  passage and the version 1 pop passages stay version 1 rule passages.
- **FR-010** (ornamented tendency tones, C8; finding 5): a leading tone or seventh resolves when its voice reaches the
  resolution pitch within one beat after tc, through at most one non-chord tone (a note whose pitch class is not in the
  chord span sounding at its onset); a tendency tone that its voice leaves inside
  the ending span (the note sounding at tc - 1 is another pitch) is checked from its last onset there; fixtures `hn.lt_retardation`, `hn.seventh_suspended` (negatives) and
  `lt.passing_away` (positive).
- **FR-011** (melody rest at a phrase end, C9; finding 11): fixture `cd.top_rest` (IAC `no_top`).
- **FR-012** (fixture coverage, C10; finding 13): fixtures `pf.crossed_pop`, `pf.beat_2_5` (a plant off the chord
  change at beat 2.5), `hn.fifths_ornamented` and `multi.octaves_and_fifths` (S-B octaves and A-T fifths at one tick).
  The Albrecht-Shanahan Euclidean example waits for MG-876 (values unverified) and is listed as deferred.
- **FR-013** (new rule, C11; finding 18): rule id `vl.dim_to_perfect_fifth`: a pair transition from interval class 6 to
  class 7 in similar motion, checked on every voice pair, severity warning; fixtures `dp.similar` (positive) and `hn.dp_contrary` (negative).
- **FR-014** (spacing runs, C12; finding 22): version 2 states that a rest in either voice does not end a spacing run;
  fixture `sp.rest_in_run`.
- **FR-015** (performed MIDI, C13; finding 3): version 2 states the preprocessing requirement `pre/1` (onsets and ends
  within PPQ/16 ticks (30 at PPQ 480) of a PPQ/4 or PPQ/6 grid point snap to it; a rest shorter than PPQ/4 ticks (120
  at PPQ 480) inside a line is bridged)
  that a located checker applies, and records it, before the definitions apply to performed MIDI.
- **FR-016** (fixture set): version 2 fixtures live in their own directory with a manifest (schema
  `mg.theory.fixture_manifest/2`) holding the version 1 and version 2 definitions sha256, the version 1 manifest sha256,
  and the sha256 of every file; the set is produced by a deterministic, offline command and checked byte for byte.
- **FR-017** (checks): CTest `governance.r6_theory_definitions_v2` (FR-001-FR-004, FR-016 and the dispositions rows,
  with a self-test) and `core.r6_theory_fixtures_v2_load` (every version 2 notes file loads as checker input; label
  invariants of US2 and US3) MUST pass, and the version 1 checks (`governance.r6_theory_definitions_frozen`,
  `governance.r6_theory_fixtures_manifest`, `core.r6_theory_fixtures_load`) keep passing.
- **FR-018** (dispositions): docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md gets one row per
  deferred finding citing the version 2 file and section.
- **FR-019** (offline, privacy): no network, no provider, 0 USD; no user paths or personal data in any file.

### Key Entities

- **Definitions version 2**: base sha256, change log (C1-C13), rule text per change.
- **Fixture set version 2**: relabelled worked examples and hard negatives, corrected `we-10c` notes, new passages,
  manifest.
- **Change-log entry**: id, source finding, section, fixtures, implementation status.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 13 of 13 deferred items have a change-log entry and a disposition row.
- **SC-002**: 139 of 139 worked-example and hard-negative labels have non-empty `expected` or `expected_absent` and 0
  rules listed in both.
- **SC-003**: Version 1 definitions, fixtures and manifest: 0 bytes changed.
- **SC-004**: Every new fixture named in the change log exists and loads (100%).
- **SC-005**: Regenerating the version 2 set reproduces every committed file byte for byte.

## Assumptions

- Version 2 is a delta document (version 1 plus changes) rather than a full copy, so each change is visible on its own
  (reversible lead decision).
- The version 2 set is authored with the experiments pipeline (`scripts/experiments/validity.py`, which authored
  version 1); the load check is C++ like `core.r6_theory_fixtures_load`.
- Implementing the version 2 rules in the reference (MG-728 reference) and the product checkers (MG-742, MG-753) is
  out of scope and listed per entry as pending; the lead assigns follow-up ids.
- New passages are small constructed passages written as data (2 bars, 2-5 voices), labelled by construction.
