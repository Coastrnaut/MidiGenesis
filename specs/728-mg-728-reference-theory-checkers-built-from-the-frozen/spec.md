# Feature Specification: Reference theory checkers built from the frozen definitions spec

**Feature Branch**: `feat/mg-728-theory-checkers`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-728 (R6-178) Reference theory checkers built from the frozen definitions spec. Why: theme T29 (Music-theory checker validation); informs paper reasons C13-R1, C15-R4, C20-R2 (moves no claim reason). Who: experiment runners and agents scripting the studio CLI, and the lead verifying evidence. Behaviour: each product checker gets a second implementation fixed in advance, so disagreement analysis is not the product agreeing with itself after the fact (C13-R1, C20-R2). Both are written by agents from the same spec, so independence is procedural (frozen spec, build order, no code access, separate tests), not a different human author; agreement with the product is therefore reported as inter-implementation agreement, never as accuracy. Basis: Huron 2001, doi:10.1525/mp.2001.19.1.1; Krumhansl & Kessler 1982, doi:10.1037/0033-295X.89.4.334; Temperley 1999, doi:10.2307/40285812; Albrecht & Shanahan 2013, doi:10.1525/mp.2013.31.1.59. Acceptance: every rule passes the hand-worked examples of the definitions spec and the R6-176 development split labels; outputs follow the shared finding schema; the protocol lists the sources read; the frozen hashes match; tests named here pass. Failure that must be detectable: the reference reads product code, changes after it is frozen, or fails a hand-worked example."

## Clarifications

### Session 2026-12-05

- Q: Why is the reference written in Python? → A: A different language and a separate code base from the C++ checkers reduce shared mistakes; the standard library keeps it offline.
- Q: May the reference use a third-party music library? → A: No: standard library only, no option (no download and no licence decision).
- Q: What happens when the reference disagrees with the definitions spec? → A: The spec wins; both implementations are scored against construction labels in E51, which is the only accuracy measure.
- Q: How does the reference relate to tests/oracles? → A: Independent of the existing oracle, which predates Round 6 and serves as a third, external anchor; E51 reports three-way agreement where the oracle covers a rule. The reference author never reads the oracle.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.
- Q: Which key profile is the default for scoring key passages? → A: `kk` with Pearson matching (lead decision, reversible); `temperley` is also scored and reported; `as` is computed but never scored as published (definitions 12.1 GAP).
- Q: What severity does a `key.estimate` result carry, which the definitions do not state? → A: `warning`, as in the R6-176 labels (lead decision, reversible; severity is not part of matching).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A second, independent implementation of every rule (Priority: P1)

The experiment E51 and the product checker features (MG-736 key module, MG-742 voice-leading checkers, MG-753 cadence
checkers) need a reference that implements the nine rules and the key-finding procedure of the frozen definitions
(docs/lab/engineering/rounds/round6/contracts/theory-definitions.md, sha256 `c89e75d8...`) before any product checker
exists. The reference reads the plain JSON note list of a passage (`mg.theory.notes/1`) and writes its located findings
in the shared format `mg.theory.finding/1` (definitions section 15), with `label_source: "checker"`.

**Why this priority**: without a second implementation fixed in advance, any disagreement analysis compares the
product with itself after the fact.

**Independent Test**: `governance.r6_theory_reference_selftest` runs the reference on every hand-worked example of the
definitions (3a-3d and the 3b contrary alternative, 4a-4b, 5a-5b, 6a-6b, 7a-7c, 8a, 9a-9f, 10a-10c, 11a-11g, 12a-12d),
built inside the test from the definitions text, and compares the findings (or key scores) with the stated results.

**Acceptance Scenarios**:

1. **Given** a hand-worked example with a stated finding (for example 3a: parallel fifths at bar 1 beat 3, tick 960,
   voices U and L), **When** the reference checks it, **Then** it reports exactly that finding (rule id, subtype,
   voices and tick equal) and no other finding of any rule the example states as absent.
2. **Given** a hand-worked example stated as no finding (for example 3d octave shift, 6b one-onset crossing, 9c inner
   voice exception, 10c rising seventh), **When** the reference checks it, **Then** it reports no finding of that rule.
3. **Given** the key examples 12a-12d, **When** the reference estimates the key with the stated profile and matching,
   **Then** the best key, runner-up and scores agree with the stated values to 4 decimals, and 12c reports C major with
   `tied: true` and tied keys [C major, C minor].
4. **Given** any finding the reference writes, **When** it is validated against the field table of definitions
   section 15, **Then** every field is present with the stated type and `definitions_sha256` equals the frozen hash.

---

### User Story 2 - Agreement with the construction labels of the development split (Priority: P1)

An experiment runner needs to know that the reference agrees with the R6-176 construction labels before it serves as
the second implementation in E51.

**Why this priority**: a reference that disagrees with the labels of the development split would only add noise to
the three-way comparison.

**Independent Test**: `governance.r6_theory_reference` runs the reference on all 415 development passages under
tests/r6/theory/fixtures/dev/ and scores each against its label.

**Acceptance Scenarios**:

1. **Given** a development passage with an `expected` finding of a rule, **When** the reference checks it, **Then** its
   findings of that rule match the expected list exactly (definitions section 15 matching: rule id, subtype, voices,
   tick, and for `cad.type` also `iac_reason` and `none_reason`): no missing and no extra finding.
2. **Given** a development passage with rules in `expected_absent`, **When** the reference checks it, **Then** it
   reports no finding of those rules.
3. **Given** a development passage with `rules_not_applicable`, **When** the reference checks it, **Then** it reports
   those rules as not applicable with the same reason and no finding of them.
4. **Given** a worked-example passage, **When** the reference checks it, **Then** its findings of every rule except
   `key.estimate` equal the `expected` list exactly.
5. **Given** a key or contradiction passage, **When** the reference estimates the key from all voices, **Then** it
   writes exactly one well-formed `key.estimate` result, and the run reports per profile (`kk`, `temperley`) how many
   key passages are correct under definitions section 12 (key in `acceptable`, any tied key in `acceptable`, or key
   null when `acceptable` is empty). This count is reported, not a pass condition: no label depends on a profile value
   (definitions 12.1), the key procedure is checked exactly by the worked examples 12a-12d, and key accuracy is
   experiment E52's measure (lead decision, reversible).
6. **Given** the run, **When** it ends, **Then** it prints per rule the number of checks and mismatches, and passes only
   with 0 mismatches on every rule and on the not-applicable sets.

---

### User Story 3 - Frozen and provably clean-room (Priority: P1)

The lead verifying evidence needs proof that the reference was written only from the definitions and cannot drift
after this feature closes.

**Why this priority**: a reference that changes after the product checkers exist, or that was written while reading
product code, gives no procedural independence.

**Independent Test**: `governance.r6_theory_reference_frozen` recomputes the sha256 of every file under
tests/r6/theory/reference/ and compares them with the frozen list in the protocol
(docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md); it also scans the reference files for any
reference to product code.

**Acceptance Scenarios**:

1. **Given** the committed reference and protocol, **When** the frozen check runs, **Then** every listed file exists
   with its listed sha256, no unlisted file exists under the directory, and the set hash matches.
2. **Given** a copy of the reference with one byte changed, a file added or a file removed, **When** the frozen check
   runs on the copy (self-test), **Then** it fails and names the file.
3. **Given** the reference files, **When** the clean-room scan runs, **Then** no file names a forbidden path (src/theory,
   src/analysis/metric_voice.cpp, src/analysis/analysis.cpp, tests/oracles/metric_family_oracle.py) or opens any path
   other than the note list, the fixture directory and the definitions file; a copy with a planted forbidden path fails.
4. **Given** the protocol, **When** a reader opens it, **Then** it states the author (the MG-728 feature agent), the date
   (2026-12-05), every source read, the files deliberately not read, and the frozen hash list.

### Edge Cases

- A passage with no chord map: the leading-tone, seventh and cadence rules are not applicable (`no_chord_map`), never
  silently empty.
- A passage with a chord map but no phrase ends: `cad.type` is not applicable (`no_phrase_end`).
- A boundary or phrase end touching an unknown roman or a chord-map gap: that check is reported as not applicable with
  `unknown_chord`, other checks continue.
- A crossed pair (negative signed interval): intervals use |h|, so parallels are still found (example 3c).
- A rest inside a transition: no parallel or hidden finding across it (D5); a rest does not end a crossing or spacing
  run.
- Empty passage or flat pitch-class distribution: `key.estimate` gives key null with reason `empty` or
  `flat_distribution`.
- Ties within 1e-9: all tied keys reported, lowest tonic then major first, `tied: true`.
- Malformed note list (missing field, wrong schema): exit with a validation error naming the field; no findings.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reference MUST implement the nine rules `vl.parallel_fifths`, `vl.parallel_octaves_unisons`,
  `vl.hidden_outer`, `vl.voice_crossing`, `vl.spacing_upper`, `vl.range`, `vl.unresolved_leading_tone`,
  `vl.unresolved_seventh`, `cad.type` and the procedure `key.estimate` exactly as defined in the frozen definitions
  (sections 2-12, decisions D1-D7); where its reading of the text is a choice, the protocol records it.
- **FR-002**: The reference MUST read the plain note list `mg.theory.notes/1` (voices in role order with notes, chord map,
  phrase ends, key, profile ranges) and MUST NOT read MIDI, MGL or label files to produce findings.
- **FR-003**: The reference MUST write each finding as an `mg.theory.finding/1` object with every field of definitions
  section 15, `label_source: "checker"` and `definitions_sha256` equal to the frozen hash, plus the rule-specific
  evidence the definitions state; rule-level and location-level not-applicable results are reported separately from
  findings with their reason (`no_chord_map`, `no_key`, `no_phrase_end`, `unknown_chord`, and `no_upper_pair` for
  `vl.spacing_upper` in a passage of fewer than three voices, the reason name of the fixture labels).
- **FR-004**: `key.estimate` MUST support the profiles `kk`, `temperley` (Pearson) and `as` (Euclidean, values marked
  unverified in the output as definitions 12.1 requires), default `kk`, with duration-weighted input, margin, runner-up,
  ties and null results per D7, and the product parameters `bass_weight` 1.0 and `final_root_boost` none.
- **FR-005**: The reference MUST be written only from the frozen definitions, the fixture contract
  (theory-fixtures.md) and the cited sources; its author MUST NOT open src/theory/**, src/analysis/metric_voice.cpp,
  src/analysis/analysis.cpp, tests/oracles/metric_family_oracle.py or the fixture generator's rule detector; the
  protocol records author, date, sources read and files not read.
- **FR-006**: The reference MUST use only the language's standard library, run under isolated mode (`python -I`), make
  zero network connections and write nothing into the repository when run.
- **FR-007**: CTest `governance.r6_theory_reference_selftest` MUST check every hand-worked example of the definitions
  (rules and key) and planted schema defects, printing `theory reference selftest: OK` only when all pass.
- **FR-008**: CTest `governance.r6_theory_reference` MUST score the reference against all development-split labels as
  in User Story 2 and print `theory reference: OK` only with 0 mismatches.
- **FR-009**: CTest `governance.r6_theory_reference_frozen` MUST compare the sha256 of every file under
  tests/r6/theory/reference/ (excluding interpreter caches) with the frozen list in the protocol, run its negative
  self-tests (changed byte, added file, removed file, planted forbidden path) and print `theory reference frozen: OK`
  only when all pass.
- **FR-010**: Findings MUST be deterministic: the same note list gives byte-identical output (sorted findings, sorted
  JSON keys).
- **FR-011**: Any later change to the frozen files MUST go to a new MG id with a new protocol entry; this feature never
  reopens.

### Key Entities

- **Note list** (`mg.theory.notes/1`): the input passage (R6-176 contract section 3).
- **Finding** (`mg.theory.finding/1`): the located output object (definitions section 15).
- **Reference result**: per passage, the list of findings, the not-applicable entries and the key estimate.
- **Protocol**: the clean-room record and frozen hash list in
  docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the hand-worked examples of the definitions (rules 3a-11g and key 12a-12d) give the stated result.
- **SC-002**: all 415 development passages are checked; the 247 rule and worked-example passages score with 0
  mismatches on every rule (and rule passages on their not-applicable sets); the 168 key and contradiction passages each
  give one well-formed key result, with per-profile correctness reported.
- **SC-003**: 100% of findings written on the development split validate against the section 15 field table.
- **SC-004**: The frozen list covers 100% of the files under the reference directory and the frozen check detects 4 of 4
  planted defects.
- **SC-005**: The three named CTests pass: `ctest --preset windows-msvc-release -R
  "^(governance\.r6_theory_reference|governance\.r6_theory_reference_selftest|governance\.r6_theory_reference_frozen)"`
  reports 3 tests, all passed.

## Assumptions

- The development split under tests/r6/theory/fixtures/dev/ (415 passages, MG-725) is the only labelled data used; the
  test split is reserved for E51.
- Labels and the definitions agree (MG-725 verified the labels with its own detector); if the reference disagrees with a
  label, the definitions text decides (Q3 of the prompts); a real label defect is reported to the lead, not patched here.
- Agreement of the reference with a product checker is reported by E51 as inter-implementation agreement, never as
  accuracy; accuracy is measured only against construction labels.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
- Dependencies: MG-725 supplies the frozen definitions, the fixture contract and the development split (read only);
  MG-651 supplies the pins manifest, which needs a class for the definitions hash the reference carries; MG-652 supplies
  the pre-merge freshness and per-area test-list tooling the new governance tests are listed by. No other feature is used.
