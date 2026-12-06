# Feature Specification: TD 9 step 4 inner-voice exception on two version 2 seventh labels (MG-882 amendment A2)

**Feature Branch**: `feat/mg-887-893-amend1206b` (group branch, slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-887 (engineering amendment followups1206b; no research id). Research recheck of MG-882 amendment A1
(research/paper ea165f0f7, docs/lab/eng-support/redteam-verification.md "MG-882 amendment A1 recheck"): A1.1 agreed,
19 of 21 relabels agreed; on `hn.seventh_held_chord_tone-chorale-k00maj-0180` and `-k01min-0183` research reads TD 9
step 4 (inner-voice exception) as applying, so neither passage has a `vl.unresolved_leading_tone` finding.
Dependencies MG-882, MG-875, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Where does the A2 reading live: in amendment A1, in a new amendment file, or in a version 3 definitions file? → A:
  A new file `theory-definitions-v2-amendment-2.md` beside A1. A1's text belongs to MG-882 (its status and A1.3 result
  lines are MG-882's to record); version 3 is reserved for the open held-degree-5 case. The fixture manifest records A2
  under `amendments.A2`.
- Q: Does the reference version number change? → A: Yes, because a checker changes (the MG-887 scope: "version bump
  only if a checker changes"): reference version 3 (MG-887) runs definitions version 2 with amendment A2, under the same
  `--definitions 2` option (no CLI change); protocol section 12.1 gains its row, the change log a row R3-1 and the
  frozen hashes block the new hashes. The change is behind `version == 2`, so version 1 output is byte-identical.
- Q: Do the two labels keep `A1` in `changes`? → A: No: A2 supersedes A1's finding for these two passages, so the
  label is the C2 relabel plus A2 (`changes` ["C2", "A2"]) and A1's table row stays as history in the A1 file.
- Q: What exactly is r in step 4 under version 2? → A: TD 9 step 3's r: the voice's first note with onset in
  [tc, tc + 480] whose pitch differs from n.pitch, n chosen by V5 and V8 item 2; step 4 applies when the voice is
  neither highest nor lowest in role order, the new span is I (i) and r.pitch = n.pitch - 4.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The two labels follow the research reading of step 4 (Priority: P1)

A researcher scoring E51 against the version 2 development split finds the two passages labelled with no
leading-tone finding, with the amendment that decides it and its deciding text.

**Why this priority**: two labels currently disagree with the research reading; E51 dev agreement would be measured
against wrong labels.

**Independent Test**: `governance.r6_theory_definitions_v2`, `core.r6_theory_fixtures_v2_load`.

**Acceptance Scenarios**:

1. **Given** the version 2 fixtures, **When** the two labels are read, **Then** neither expects a
   `vl.unresolved_leading_tone` finding, both list the rule in `expected_absent`, and both record the amendment in
   `changes`.
2. **Given** the other 19 labels amendment A1 relabelled and every other version 2 file, **When** compared with the
   files before this feature, **Then** they are byte-identical (only the two labels and the manifest change).
3. **Given** the version 1 fixtures, **When** compared, **Then** they are byte-identical.

---

### User Story 2 - The reference checkers agree with the two labels (Priority: P1)

**Why this priority**: the reference (MG-875) and the labels must change together, or the dev agreement shows two
mismatches.

**Independent Test**: `governance.r6_theory_reference`, `governance.r6_theory_reference_frozen`,
`governance.r6_theory_reference_selftest`.

**Acceptance Scenarios**:

1. **Given** the version 2 development split, **When** the reference runs, **Then** 0 mismatches and 0 known label
   defects.
2. **Given** a passage where an inner voice leaves the leading tone inside the ending span and plays degree 5 again
   with an onset in [tc, tc + 480] over I (i), **When** the reference runs with definitions version 2, **Then** no
   leading-tone finding; the same in the highest or lowest voice, or over a chord other than I (i), **Then** a finding.
3. **Given** any version 1 passage, **When** the reference runs without options, **Then** its output is unchanged.
4. **Given** the changed reference files, **When** the frozen check runs, **Then** the protocol's frozen hashes match.

### Edge Cases

- The voice holds degree 5 over tc without playing it again (no onset in the window, so no r): not decided here (a
  version 3 question); the reference keeps its current verdict for it.
- A passage where the inner voice's r is degree 5 but another note lies between n and r inside the window: step 4
  tests only r (TD 9 step 3 meaning), so the exception applies.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A new amendment A2 to the version 2 definitions MUST state the reading: V8 item 3 keeps TD 9 step 4
  unchanged and r keeps its TD 9 step 3 meaning (the voice's first note with onset in [tc, tc + 480] whose pitch
  differs from n.pitch), with n chosen by V5 and V8 item 2; it quotes TD 9 step 4 and records the research recheck. It
  is the file `theory-definitions-v2-amendment-2.md` beside amendment A1.
- **FR-002**: The two labels MUST carry no `vl.unresolved_leading_tone` finding, list the rule in `expected_absent`
  and have `changes` ["C2", "A2"]; the fixture manifest MUST be regenerated by the fixture generator and record A2's sha256.
- **FR-003**: The reference checker (definitions version 2) MUST apply step 4 with that r before the V8 item 1 test;
  version 1 behaviour MUST stay unchanged.
- **FR-004**: The reference protocol MUST gain a section 9 entry (FR-011 of MG-875) quoting TD 9 step 4 as the
  deciding text, a reference version 3 row, a change-log row and the new frozen hashes.
- **FR-005**: No other label, note list, definitions file or product checker changes; the change is in the dev split.

### Key Entities

- **Version 2 label**: passage id, expected findings, expected_absent, changes (C ids and amendments).
- **Amendment A2**: deciding text, affected passages, recheck record.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 mismatches and 0 known label defects on the 158 version 2 development passages.
- **SC-002**: 2 labels and the manifest change; 156 other version 2 labels, all notes and all version 1 files are
  byte-identical.
- **SC-003**: 0 test-split numbers move (both passages are dev passages).

## Assumptions

- Research's recheck (ea165f0f7) is the deciding input; it is recorded in A2, not re-derived.
- Amendment A1's own text (status and A1.3 result line) belongs to MG-882 and is not edited here; A2 points to it.
- Offline; no provider; Python only in scripts/experiments (the experiment and evidence pipeline).
