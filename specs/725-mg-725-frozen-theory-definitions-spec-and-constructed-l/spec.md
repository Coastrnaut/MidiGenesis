# Feature Specification: Frozen theory definitions spec and constructed labelled fixtures

**Feature Branch**: `feat/mg-725-theory-definitions`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-725 (R6-176) Frozen theory definitions spec and constructed labelled fixtures. Why: theme T29 (Music-theory checker validation); informs paper reasons C15-R1, C15-R4, C13-R1 (inventory.md; moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: every theory rule and the key estimate can be scored against labels known by construction, including near misses, under definitions fixed before any checker exists (C15-R4, C13-R1). Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59. Acceptance: the definitions spec cites a source for every rule and has at least one hand-worked example per rule; its sha256 is in the manifest and the governance check fails if it changes; at least 200 positives and 200 hard negatives per rule in the test split and 4,320 key passages; every label carries its construction parameters; manifest hashes match; no passage is derived from an existing piece. Failure that must be detectable: a label disagrees with its construction parameters, a rule lacks hard negatives, or the definitions spec changes after it is frozen."

## Clarifications

### Session 2026-12-05

- Q: Who decides the labels? → A: The construction: each planted instance is created by an operation with a known rule label; no checker output is used as a label.
- Q: Definition source? → A: Only the cited works above, with page or section locators; a rule the sources do not define precisely gets an explicit documented convention, marked as a convention.
- Q: Accidental instances? → A: Generation rejects passages containing unplanted instances by an exhaustive brute-force check of the definition, recorded per passage.
- Q: MGL or SMF? → A: SMF and plain JSON note lists for checkers, MGL where the passage is expressible, so CLI and MCP paths are tested.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One frozen definition of every theory rule (Priority: P1)

The reference checkers (MG-728), the product checkers (MG-742, MG-753), the key module (MG-736) and the experiments
E51 and E52 must all score the same rules. Before any of them is written, one definitions document states each of the
nine rules (parallel fifths; parallel octaves and unisons; hidden fifths and octaves in the outer voices; voice
crossing; spacing wider than an octave between adjacent upper voices; range against the instrument profile; unresolved
leading tone; unresolved chordal seventh; cadence type at phrase ends) and the key-finding procedure, each with a cited
source and locator, at least one hand-worked example, its documented conventions where the sources are silent, and
the shared located-finding format. The document is frozen: its sha256 is recorded in the fixture manifest and any later
change is caught.

**Why this priority**: every later checker and both experiments depend on one fixed definition; a definition that
moves after a checker exists makes every accuracy figure circular.

**Independent Test**: `governance.r6_theory_definitions_frozen` recomputes the definitions document's sha256 and
compares it with the manifest, and checks that every rule section has a source citation and a worked example.

**Acceptance Scenarios**:

1. **Given** the committed definitions document and the manifest, **When** `governance.r6_theory_definitions_frozen`
   runs, **Then** the recomputed sha256 equals the manifest value and the check passes.
2. **Given** a copy of the definitions document with one byte changed, **When** the check runs on it, **Then** it
   fails and reports the hash mismatch.
3. **Given** the definitions document, **When** the check reads each of the nine rule sections and the key-procedure
   section, **Then** each has at least one cited source with a locator and at least one hand-worked example; a copy
   with a rule's source line or example removed fails the check and names the rule.
4. **Given** a reader of the definitions document, **When** they look up a source gap (Albrecht-Shanahan 2013 profile
   values, the "temperley" library naming, SATB ranges), **Then** the gap is stated as a gap with the feature that must
   resolve it, and no unverified value is presented as verified.

---

### User Story 2 - Labelled constructed passages for every rule (Priority: P1)

An experiment runner scoring a theory checker needs passages whose correct findings are known because they were
planted by construction: positives at a known bar, beat and voice pair, and hard negatives (near misses) that look like
a finding but are not one under the frozen definitions. Each passage comes as a standard MIDI file, a plain JSON note
list and, where expressible, an MGL plan, with a label file beside it that carries the construction parameters.

**Why this priority**: precision and recall against construction labels is the only accuracy measure of E51; without
near misses a checker that over-reports looks perfect.

**Independent Test**: `governance.r6_theory_fixtures_manifest` regenerates the development and test splits from the
fixed seed, compares every hash with the manifest, counts positives and hard negatives per rule, and re-derives each
label from its construction parameters.

**Acceptance Scenarios**:

1. **Given** the generator and the fixed seed, **When** the test split is generated, **Then** it holds at least 200
   positives and at least 200 hard negatives for each of the nine rules.
2. **Given** the seven named near misses (contrary fifths, fifths across a rest, fifth to twelfth by contrary motion,
   static doubled octaves, leading tone in an inner voice moving down by the inner-voice exception, crossing for one
   onset only, spacing exactly an octave), **When** the test split is counted, **Then** each named near miss is present
   with its own label, and each rule without a named near miss has other near misses labelled as such.
3. **Given** any passage, **When** its label is read, **Then** it carries the construction parameters (texture, key,
   seed, background, plant case, bar, beat, voices) and the expected findings, each with rule id, voices, bar, beat and
   tick.
4. **Given** a copy of the fixtures where one label's location or rule is altered so that it no longer follows from
   its construction parameters, **When** the manifest check runs, **Then** it fails and names the passage.
5. **Given** a copy where one rule has no hard negative, **When** the check runs, **Then** it fails and names the rule.
6. **Given** a generated passage, **When** the generator's exhaustive check of every definition runs on it, **Then**
   it contains exactly the planted instances and no unplanted one; the number of rejected draws is recorded in the
   label.

---

### User Story 3 - Key passages in all 24 keys and contradiction cases (Priority: P1)

The key-estimation experiment E52 needs 4,320 passages, 24 keys in six classes (clear diatonic, melody only, bass and
chords only, modal Dorian and Mixolydian, relative-pair ambiguous, chromatic and pentatonic controls) at 2, 4 and 8
bars, ten variants per cell, each labelled with its constructed key or set of acceptable keys, plus contradiction cases
whose chord map is in a different key than the notes.

**Why this priority**: E52 runs before any experiment that cites the realised-key check.

**Independent Test**: the manifest check counts the key passages per class, key and length and re-derives each key
label from the passage notes and its construction parameters.

**Acceptance Scenarios**:

1. **Given** the generated key set, **When** it is counted, **Then** it has exactly 4,320 passages: 432 cells (24 keys x
   6 classes x 3 lengths) with 10 variants each.
2. **Given** a key passage, **When** its label is checked against its notes, **Then** the constructed properties hold
   (pitch content inside the declared collection, the class conditions such as equal durations for the chromatic and
   relative-pair controls) and a chromatic control is labelled with no key and the reason flat distribution.
3. **Given** a contradiction case, **When** its label is read, **Then** it names the key of the notes and the different
   key of the chord map, and the chord map in the passage really belongs to that other key.

---

### User Story 4 - Fixtures readable by the core, the CLI and the reference checkers (Priority: P2)

The core checkers and the studio CLI read MIDI and MGL; the reference checkers read the plain JSON note list. All three
forms of a passage must hold the same notes.

**Why this priority**: a fixture that one consumer reads differently from another turns a format difference into a
false disagreement between checkers.

**Independent Test**: `core.r6_theory_fixtures_load` loads every committed development-split passage through the
core MIDI reader, the core MGL compiler and the core JSON reader and compares the notes.

**Acceptance Scenarios**:

1. **Given** a committed development passage, **When** its MIDI file and its JSON note list are loaded by the core,
   **Then** they hold the same notes (track, onset, duration, pitch) in the same voice order.
2. **Given** a passage with an MGL plan, **When** the plan is compiled by the core, **Then** its notes equal the JSON
   note list, and its chord map equals the note list's chord map.
3. **Given** a passage label, **When** the core reads it, **Then** every expected finding refers to voices that exist in
   the passage and to a tick at which those voices sound.

### Edge Cases

- A passage contains an instance nobody planted (for example a hidden octave produced by the background): the
  generator rejects it and draws again; it never enters a split.
- A rule the sources leave open (crossing persistence, rest handling, tie order): the frozen document states the
  chosen convention and marks it as a convention, so labels never depend on an unstated choice.
- A near miss that is a finding under an alternative reading (crossing for one onset under the strict reading, hidden
  octave with only the lower voice stepping): the label carries the reading under which it would become a finding.
- A flat pitch-class distribution: the key label is no key with a reason, never an arbitrary key.
- A pentatonic or relative-pair passage: the label is a set of acceptable keys, never a single invented key.
- A passage MGL cannot express: the label says so and the MIDI and JSON forms remain.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The definitions document MUST state each of the nine rules and the key-finding procedure operationally
  (inputs, condition, location, evidence), cite at least one source with a page or section locator for each, and give
  at least one hand-worked example per rule.
- **FR-002**: Rule details that no cited source fixes MUST be stated as explicit conventions and marked as such; source
  disagreements MUST be stated with the chosen reading. The seven readings research left to engineering are fixed by the
  reversible lead decisions D1-D7 (Assumptions) and the document states each one.
- **FR-003**: The definitions document MUST define the shared located-finding format (rule id, subtype, tracks, voices,
  bar, beat, tick, severity, evidence, label source) used by every later checker and by the fixture labels.
- **FR-004**: The definitions document MUST name key profiles by work and year with their values and provenance,
  state that the Albrecht-Shanahan 2013 values are unverified and must be verified by MG-736, state that the "temperley"
  identifier of some libraries names the Kostka-Payne 2007 profile, and claim no SATB range values.
- **FR-005**: The sha256 of the definitions document MUST be recorded in the fixture manifest before any fixture is
  generated; `governance.r6_theory_definitions_frozen` MUST fail when the document's hash differs from the manifest or
  when a rule section lacks a source or a worked example. A later feature never edits the frozen document: a different
  definition is a new document with a new rule id or version under its own MG id.
- **FR-006**: A seeded generator MUST build small constructed passages in three textures (two-voice, four-voice
  chorale, pop melody-chords-bass) with planted positives and hard negatives for every rule, and key passages and
  contradiction cases, from parameters alone; no passage may be derived from an existing piece.
- **FR-007**: The test split MUST hold at least 200 positives and 200 hard negatives per rule; every one of the seven
  named near misses MUST appear in both splits; the development split MUST be disjoint in seeds from the test split.
- **FR-008**: The key set MUST hold 4,320 passages (24 keys x 6 classes x 3 lengths x 10 variants); contradiction cases
  MUST be outside that count.
- **FR-009**: Labels MUST come from construction only (no checker output is ever used as a label); each label MUST carry its construction parameters, its expected
  findings in the shared format with `label_source: construction`, the rules expected absent, and the number of
  rejected draws.
- **FR-010**: Every generated passage MUST be checked by an exhaustive brute-force implementation of the frozen
  definitions to contain exactly its planted instances; a passage with an unplanted instance MUST be rejected and the
  draw repeated, and the number of rejected draws MUST be recorded in the passage's label.
- **FR-011**: Every passage MUST be written as a standard MIDI file and a plain JSON note list for checkers, plus an
  MGL plan where the passage is expressible (so the CLI and MCP paths can be tested), with the label file beside them;
  a label states when no MGL form exists.
- **FR-012**: A manifest MUST record the definitions sha256, the generator's sha256, the seeds, the per-rule and per-class
  counts, and hashes of every generated file grouped so that a changed passage is located;
  `governance.r6_theory_fixtures_manifest` MUST regenerate both splits and the key set and fail on any hash or count
  mismatch, on a label that disagrees with its construction parameters, or on a rule without hard negatives.
- **FR-013**: `core.r6_theory_fixtures_load` MUST load the committed development split through the core MIDI, MGL and
  JSON readers and fail when the formats disagree or a label refers to a voice or tick that does not exist.
- **FR-014**: All generation and checks MUST run offline, with no provider call and no outbound connection; Python runs
  with `python -I` and the standard library only; the Qt-free core stays Qt-free. Fixtures, labels, manifest and
  evidence contain no credential, user home path or personal data.
- **FR-015**: The feature adds no studio CLI command, exit code or diagnostic code; the checks report pass or fail
  through their test output (`theory definitions frozen: OK`, `theory fixtures manifest: OK`,
  `r6_theory_fixtures_load_check: OK`) and name each failing file, passage or rule.
- **FR-016**: The test runs are recorded as evidence under `.autonomy/evidence/MG-725/` (command, exit code, log sha256,
  source revision).

### Key Entities

- **Definitions document**: the frozen statement of the nine rules and the key procedure, its conventions, sources and
  worked examples, and the finding format.
- **Passage**: a short constructed piece of music in one texture and key, with voices in a fixed role order and an
  optional chord map and phrase ends.
- **Label**: the construction record of a passage: parameters, expected findings, rules expected absent, hard-negative
  tag, rejected draws.
- **Split**: development or test, each drawn from its own seed range.
- **Key passage**: a passage of one key class, key and length with a key label (a key, a set of acceptable keys, or no
  key with a reason).
- **Manifest**: hashes of the definitions document, the generator and every generated file group, plus counts and seeds.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 9 of 9 rules and the key procedure have a cited source with a locator and at least one hand-worked
  example in the definitions document.
- **SC-002**: A one-byte change to the definitions document is detected in 100% of trials by the frozen check.
- **SC-003**: The test split holds at least 200 positives and 200 hard negatives for each of the 9 rules; all 7 named
  near misses are present.
- **SC-004**: The key set holds exactly 4,320 passages, 10 per each of the 432 cells.
- **SC-005**: 100% of labels carry construction parameters, and an altered label is detected by the manifest check.
- **SC-006**: Regenerating the splits from the fixed seed reproduces every manifest hash exactly.
- **SC-007**: 0 passages contain an unplanted instance under the exhaustive definition check; 0 passages derive from
  an existing piece.
- **SC-008**: The three named tests pass: `ctest --preset windows-msvc-release -R
  "^(governance\.r6_theory_fixtures_manifest|governance\.r6_theory_definitions_frozen|core\.r6_theory_fixtures_load)"`.

## Assumptions

- The research input RP-183 (docs/lab/eng-support/theory-definitions/) is the literature basis; the frozen document
  cites primary sources directly and states which were read only as metadata.
- Labels never depend on a key-profile value, so the Albrecht-Shanahan value gap does not block this feature.
- The development split is committed; the test split and the key set are regenerated on demand byte-identically and
  pinned by group and set hashes in the manifest (reversible lead decision D8), so "manifest hashes match" is checked by
  regeneration.
- Fixture range profiles are constructed conventions, not claims about real instruments (one profile follows Huron's
  registral compass).
- No provider, no network, no spend (0 USD); no listening or participant step.
- Reversible lead decisions (2026-12-05) on the seven readings RP-183 left to engineering; each is stated in the
  definitions document, and labels that would change under the other reading carry a `reading_dependent` tag:
  - **D1 crossing persistence**: a voice crossing needs at least 2 consecutive inverted onsets of the pair; a single
    inverted onset is not a finding, so `hn.crossing_one_onset` stays a hard negative (tag: `strict`).
  - **D2 hidden-interval exception**: Huron 2001: no finding when at least one of the two outer voices moves by step;
    a case where only the lower voice steps is a near miss tagged `upper_step`.
  - **D3 IAC breadth**: the broad reading (Hutchinson): inverted dominant, leading-tone chord or tonic not in the top
    voice still give an IAC, with `iac_reason` listing why, so the narrower Open Music Theory reading is recoverable.
  - **D4 parallel only**: fifths and octaves count only in parallel (similar) motion; contrary-motion consecutive fifths
    and octaves are hard negatives tagged `consecutive`; no separate consecutive rule in this feature.
  - **D5 rests**: any rest in either voice between two onsets breaks the pair (convention).
  - **D6 matching**: Pearson correlation for the Krumhansl-Kessler and Temperley profiles; Euclidean distance over
    distributions normalised to sum 1 for Albrecht-Shanahan (the published AS procedure, per its abstract). No label
    depends on this choice.
  - **D7 ties and flat input**: two scores are tied when they differ by at most 1e-9 (absolute tolerance, not
    rounding); all tied keys reported with `tied: true`; the
    reported key is the lowest tonic pitch class, major before minor; a flat or empty distribution gives `key: null`
    with reason `flat_distribution` or `empty`.

## Red-team fold-in and follow-up (2026-12-05)

The blind research red team (2 blockers, 13 major, 10 minor) reviewed the draft before the freeze. Folded into the
frozen definitions and fixture contract: both blockers (example 3b alternative; key scoring by `acceptable`, label
field `construction_key`, `key.estimate` over all voices at tick 0); majors 3 (input scope: quantised and legato), 5
(leading tone and seventh: last onset in the ending span, resolution within one beat), 6 (a rest within the beat ends
the line: no finding; `lt.rest` became `hn.lt_line_ends`), 7 (inner-voice exception only into I), 8 (out-of-vocabulary
chords `unknown`, not checked), 9 (octave shifts are not parallels), 11 (cadence top = last onset in the final span;
`no_top`), 12 (V4/3 -> I6 rising seventh), 14 (`rest_bridged`, `hc_v7`, `dc_broad` tags; held or re-struck unison),
15 (`cad.type` subtype `none` with `none_reason` at every phrase end); from major 13 plants at every grid position
including first and last transitions, `pf.crossed`, worked examples 12c (first-place tie) and 12d (non-C tonic); and
the minors (except part of 22, which is now only stated).

Deferred to the **MG-725 follow-up (id assigned in the amendment window)**, listed in section 16 of the definitions:

- M4: a time-based persistence reading of voice crossing (D1 stays a documented reversible decision).
- M10: pop voice separation for polyphonic pad tracks and the pop scope of spacing, crossing and the leading-tone rule
  (product work; pop findings are documented as convention only).
- M13 (rest): crossed-pair parallels in more textures, ornamented fifths, several findings at one tick, generated
  retardations and suspended sevenths, a melody rest at a phrase end, an Albrecht-Shanahan Euclidean example (values
  still unverified, MG-736).
- M5 clause "an LT or seventh left by a non-step inside the ending span" (ambiguous as written).
