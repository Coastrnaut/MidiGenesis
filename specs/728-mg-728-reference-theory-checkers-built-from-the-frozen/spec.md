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
scripts/experiments/theory_reference/ and compares them with the frozen list in the protocol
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
  phrase ends, key, profile ranges); the `check` command and the rule functions MUST NOT read MIDI, MGL or label files
  (only the dev test mode reads labels, to score). The chord map is never an input to `key.estimate`.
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
  src/analysis/analysis.cpp, tests/oracles/**, scripts/experiments/** (the fixture generator and its helpers) other than the reference's own directory
  scripts/experiments/theory_reference/ and the move reads listed in protocol section 3,
  docs/lab/eng-support/theory-definitions/ or out/mg725-redteam/; the protocol records author, date, sources read, the
  authoring session's opened-file list (the lead checks it against the tool log) and files not read. In the other
  direction (red-team B5), the product checker features (MG-736, MG-742, MG-753) and their agents MUST NOT open
  scripts/experiments/theory_reference/** (the reference's directory; tests/r6/theory/reference/** before the move of
  protocol section 11) or the protocol's reading-decisions and adjudication sections; they call the `check`
  command only and record this in their specs; the MG-728 author writes none of them.
- **FR-006**: The reference MUST use only the language's standard library, run under isolated mode (`python -I`), make
  zero network connections and write nothing into the repository when run.
- **FR-007**: CTest `governance.r6_theory_reference_selftest` MUST check every hand-worked example of the definitions
  (rules and key, values to 4 decimals = within 5e-5), cross-check the typed worked examples with the MG-725 we-* note
  lists (bass_pc excluded), run the synthetic cases of the red-team fold-in (unknown chords, gaps, minor v, key null,
  crossing over E(i, j), D7 order and tolerance, Euclidean normalisation, the leading-tone note and window, the
  inner-voice exception in minor and never in the bass) and the planted input defects, printing `theory reference
  selftest: OK` only when all pass.
- **FR-008**: CTest `governance.r6_theory_reference` MUST score the reference against all development-split labels as
  in User Story 2 and print `theory reference: OK` only with 0 unadjudicated mismatches: a mismatch is allowed only for
  a passage in the known-label-defects list (by passage id, each with the deciding definitions sentence), whose count is
  printed.
- **FR-008a** (blind first, red-team B2): the reference is first built from the frozen text and the selftest without
  opening any development label (version v1, its sha256 in the protocol); the first dev run's per-rule mismatch counts
  are reported in the protocol as the independence measure; every later change has one adjudication row (passage id,
  rule, reference output, label, quoted deciding sentence and section, verdict `reference defect`, `label defect` or
  `text ambiguity`, change made). Only a `reference defect` changes code; a `text ambiguity` goes to the lead as a
  definitions-version request and is never settled by copying a label; no row is decided by "matches the label" alone.
- **FR-009**: CTest `governance.r6_theory_reference_frozen` MUST compare the sha256 of every file under
  scripts/experiments/theory_reference/ (excluding interpreter caches) with the frozen list in the protocol, run its negative
  self-tests (changed byte, added file, removed file, planted forbidden path) and print `theory reference frozen: OK`
  only when all pass.
- **FR-010**: Findings MUST be deterministic: the same note list gives byte-identical output (sorted findings, sorted
  JSON keys).
- **FR-011**: Any later change to the frozen files MUST go to a new MG id with a new protocol entry; this feature never
  reopens. A post-freeze change needs a quoted definitions sentence showing the reference was wrong, made without
  reading the C++ checkers; the frozen v-freeze files are kept, and E51 reports agreement with them as the
  pre-registered result, later versions as secondary (red-team M10).
- **FR-012**: The reading decisions of section "Reading decisions" below are part of this specification; the reference
  implements them and the protocol repeats them.

### Key Entities

- **Note list** (`mg.theory.notes/1`): the input passage (R6-176 contract section 3).
- **Finding** (`mg.theory.finding/1`): the located output object (definitions section 15).
- **Reference result**: per passage, the list of findings, the not-applicable entries and the key estimate.
- **Protocol**: the clean-room record and frozen hash list in
  docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the hand-worked examples of the definitions (rules 3a-11g and key 12a-12d) give the stated result.
- **SC-002**: 247 of 247 rule and worked-example passages score with 0 unadjudicated mismatches on every rule (and the
  216 rule passages on their not-applicable dicts); key and contradiction correctness (168 passages) is reported per
  class and profile, not required; `key.estimate` passes on the worked examples 12a-12d plus the property tests.
  Wording rule: "0 mismatches on dev" is an agreement check between two agent implementations (this reference and the
  MG-725 detector that wrote the labels), never an accuracy result and never an E51 number.
- **SC-003**: 100% of findings written on the development split validate against the section 15 field table.
- **SC-004**: The frozen list covers 100% of the files under the reference directory and the frozen check detects 4 of 4
  planted defects (changed byte, added file, removed file, planted forbidden path or network import).
- **SC-006**: Every change after the blind v1 has an adjudication or fold-in row in the protocol; 0 rows are decided by
  "matches the label" alone.
- **SC-005**: The three named CTests pass: `ctest --preset windows-msvc-release -R
  "^(governance\.r6_theory_reference|governance\.r6_theory_reference_selftest|governance\.r6_theory_reference_frozen)"`
  reports 3 tests, all passed.

## Reading decisions

Pinned before the freeze (red-team M3); R-numbers are used in the protocol.

| id | point the definitions leave open | decision |
|---|---|---|
| RD1 | bass none at a span onset (the lowest voice rests) | not root position and not a chord tone: no PAC, IAC or HC (DC and PC carry no position condition) |
| RD2 | minor v -> i | v is outside the minor vocabulary, so the span is unknown: `not_applicable` `unknown_chord` (section 2), never a `cad.type` finding |
| RD3 | equal spans across a phrase end | merged as section 2 says; then no span starts at the phrase end, so `unknown_chord` |
| RD4 | before the first and after the last span; contiguity | not a gap, no boundary; merging needs touching spans; a gap between spans is an unknown span |
| RD5 | scale degrees of the rising-seventh exception | degree 2 = tonic + 2; degree 3 = tonic + 4 (major), + 3 (minor); degree 5 = tonic + 7; a step is + 1 or + 2 |
| RD6 | resolution window end | closed [tc, tc + 480]: a rest exactly at tc + 480 ends the line; a different pitch there is r |
| RD7 | the note n at a boundary | the last onset in [ta, tc), ta the merged span's start, never the note sounding at tc - 1 |
| RD8 | runner-up and margin under ties | the second key of the D7 ranking (keys tied for best first, then by score): a first-place tie has margin 0; for 12b the runner-up is C major |
| RD9 | D7 order | sort key (tonic_pc, major before minor) among keys within 1e-9 (absolute) of the best |
| RD10 | modes other than major/minor; romans with key null | a key mode other than major or minor is refused (exit 5); with key null the three tonal rules are `not_applicable` `no_key` |
| RD11 | `iac_reason` for viio | every unmet PAC condition is listed (inversion, soprano_not_tonic or no_top, leading_tone_chord), sorted |
| RD12 | `top` on the tf - 1 fallback | the evidence `top` is that held pitch; none when neither reading applies |
| RD13 | bass of a span (red-team M2) | the sounding lowest voice at the span onset; the chord map's `bass_pc` and `symbol` are never read |
| RD14 | pitch-class vector (red-team M4) | integer ticks per pitch class, fixed order 0..11; empty = all zero, flat = all equal integers |
| RD15 | not-applicable shape (red-team M1) | rule level `{rule: reason}` with `no_upper_pair` for `vl.spacing_upper` below three voices (MG-725 fixture convention) |

## Red-team fold-in

Research blind red team of 2026-12-05 (out/mg728-redteam/findings.md on the research worktree): 5 blockers, 10 majors,
8 minors. Folded in: B1 (SC-002, key reported), B2 (FR-008a, blind v1 and adjudication rows in the protocol), B3
(FR-008 known-label-defects list), B4 (contract scoring reading), B5 (FR-005 both directions, contract), M1 (FR-003,
RD15, contract), M2 (RD13; we-10c recorded as a fixture defect), M3 (Reading decisions RD1-RD12), M4 (RD14), M5 and M9
(FR-007 synthetic cases), M6 (contract validation list, exit 5; exit 1 for an internal error), M7 (FR-005, wider scan
list, opened-file list in the protocol), M8 (FR-007 cross-check), M10 (FR-011), m1 (tracks checked), m2 (sort key), m3
(4 decimals = 5e-5), m4 (FR-002), m5 (FR-002), m6 (contract), m7 (31 worked-example passages include 3b-alt), m8 (M7).

Label content (filling expected_absent and the not-applicable entries on the MG-725 labels) is deferred to MG-874
(lead decision 2026-12-05, shared exact-multiset scoring rule in contracts/reference-cli.md).
Deferred to MG-875 (MG-728 red-team follow-up): none of the 23 findings; one row per finding in
[redteam-dispositions.md](redteam-dispositions.md). Outside this feature's files and left for the
MG-725 follow-up id (frozen MG-725 files are not edited here): the we-10c chord map `bass_pc` (M2) and the double listing
of cad.type in the 12 hn.cadence_* labels (B4); both are recorded in the test's known-fixture notes and do not change a
score. The opened-file list in the protocol is self-reported; the lead's extraction from the tool log (M7) is a lead
step outside the feature.

## Assumptions

- The development split under tests/r6/theory/fixtures/dev/ (415 passages, MG-725) is the only labelled data used; the
  test split is reserved for E51.
- Labels are the MG-725 detector's output from the same text (theory-fixtures.md section 1.3), so agreement with them
  is not independent evidence: the blind v1 counts are (FR-008a). If the reference disagrees with a label, the
  definitions text decides (Q3); a real label defect is listed by passage id and reported to the lead, not patched.
- Agreement of the reference with a product checker is reported by E51 as inter-implementation agreement, never as
  accuracy; accuracy is measured only against construction labels.
- Offline only, zero outbound connections, 0 USD; no provider is contacted.
- Dependencies: MG-725 supplies the frozen definitions, the fixture contract and the development split (read only);
  MG-651 supplies the pins manifest (no rule needed after the move to scripts/experiments/; its scan covers tests/ only); MG-652 supplies
  the pre-merge freshness and per-area test-list tooling the new governance tests are listed by. No other feature is used.
