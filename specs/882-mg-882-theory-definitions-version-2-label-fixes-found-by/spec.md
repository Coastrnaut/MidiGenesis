# Feature Specification: Theory definitions version 2 label fixes found by MG-875 (MG-882)

**Feature Branch**: `feat/mg-882-809-theory-fixes-exp`

**Created**: 2026-12-06

**Status**: Draft

**Input**: Round 6 amendment followups1206 entry MG-882 (ledger scope and acceptance; round6-plan.md amendment section):
the 21 version 2 label defects that the MG-875 reference checkers decided against the MG-874 labels
(`KNOWN_LABEL_DEFECTS[2]` of the reference test, adjudication rows B1 and B2 of
docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md, MG-875 research R6).

## Clarifications

### Session 2026-12-06

Autonomous run: answers are documented lead defaults (reversible).

- Q: Does the V6 fix need a version 3 file, or can a version 2 amendment carry it? → A: A version 2 amendment file
  (A1). No rule sentence changes; the amendment fixes which label the last V6 sentence describes. The version 2 file
  and its sha256 stay frozen (FR-001, FR-002).
- Q: Which evidence fields do the corrected label findings carry? → A: The construction style of the version 2
  generator: crossing `persistence_ticks`; leading tone `leading_tone` and `resolution`; seventh `seventh` and
  `resolution`; plus `key` for the tendency tones. Evidence is not part of the match key (TD 15) (FR-003).
- Q: Does this feature wait for the research recheck before reporting? → A: No; the recheck request is recorded in
  the amendment (status `research recheck pending`) and the tasks.md recheck task stays open; the lead forwards it to
  research (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Version 2 crossing labels follow V6 (Priority: P1)

Experiment E51 scores product checkers against the version 2 labels. Six passages (worked examples `we-3c`, `we-6b`
and four `hn.crossing_one_onset` passages) carry no `vl.voice_crossing` finding although each has one inverted onset
that stays inverted for at least one beat, which V6 makes a finding. V6 also says "`hn.crossing_one_onset` of
version 1 (one inverted quarter) stays a negative", which contradicts its own rule. After this feature a version 2
amendment fixes the reading of that sentence (it describes the frozen version 1 label, not a version 2 verdict), and
the six labels carry the one finding V6 requires.

**Why this priority**: E51 would otherwise count every correct version 2 crossing finding as a false positive.

**Independent Test**: `test_theory_reference.py dev` scores the six passages with no exclusion and reports 0
mismatches for `vl.voice_crossing`.

**Acceptance Scenarios**:

1. **Given** the corrected version 2 fixtures, **When** the reference scores `we-6b` (one inverted onset lasting 480
   ticks), **Then** the label holds exactly one `vl.voice_crossing` finding on U-L at tick 480 and the scores agree.
2. **Given** the amendment and V6, **When** a reader looks for a passage where both texts give a different verdict,
   **Then** there is none: the amendment states that the V6 sentence names the version 1 label (kept in the frozen
   version 1 fixtures) and that under version 2 a single inverted onset lasting at least one beat is a finding.
3. **Given** the version 1 fixtures, **When** the frozen version 1 check runs, **Then** `hn.crossing_one_onset` is
   still a negative there and every version 1 file is byte-identical.

---

### User Story 2 - Version 2 tendency-tone labels follow V8 (Priority: P1)

Fifteen passages (14 for `vl.unresolved_leading_tone`, one for `vl.unresolved_seventh`) were relabelled by MG-874 C2
without re-deriving V8 item 2: a tendency tone left inside the ending span for another note and not resolved within
the beat is a finding at its onset. After this feature their labels carry those findings (17 leading-tone findings,
one seventh finding, 18 in all as row B2 counts; severity `info` on a pop melody by V7 (13 findings), `warning`
otherwise). The full list is the table "Label fixes" below.

**Why this priority**: same as story 1, for the tendency-tone rules.

**Independent Test**: `test_theory_reference.py dev` scores the 15 passages with no exclusion, 0 mismatches.

**Acceptance Scenarios**:

1. **Given** `hn.seventh_held_chord_tone-chorale-k04min-0189`, **When** scored, **Then** the label holds one
   `vl.unresolved_seventh` finding on A at tick 2880 and the reference agrees.
2. **Given** `cd.pac_appoggiatura-pop-k04min-0201`, **When** scored, **Then** the label holds the two melody
   leading-tone findings (ticks 960 and 4800, severity `info`).

---

### User Story 3 - Corrected set frozen and the exclusion list empty (Priority: P1)

The lead freezes the corrected fixtures by hash and empties the known-label-defects list of version 2 so that any
future disagreement fails the reference check instead of being excluded.

**Independent Test**: `governance.r6_theory_definitions_v2` regenerates the set from committed inputs and matches every
file and manifest hash; `governance.r6_theory_reference` prints `v2: known label defects excluded 0`.

**Acceptance Scenarios**:

1. **Given** the regenerated set, **When** the manifest is read, **Then** it records the sha256 of every version 2
   file, of the version 2 definitions (unchanged) and of the amendment.
2. **Given** the reference test, **When** `dev` runs, **Then** `KNOWN_LABEL_DEFECTS[2]` is empty and the result is
   `theory reference: OK`; **When** `frozen` runs, **Then** the protocol's frozen-hash block matches the changed test
   file and a protocol change-log entry names MG-882.

### Label fixes (rows B1 and B2; voices, tick, severity)

| passage | rule | findings |
|---|---|---|
| we-3c | vl.voice_crossing | U-L 960 warning (persistence 960) |
| we-6b | vl.voice_crossing | U-L 480 warning (persistence 480) |
| hn.crossing_one_onset-chorale-k01min-0087 | vl.voice_crossing | A-T 960 warning (960) |
| hn.crossing_one_onset-chorale-k04min-0093 | vl.voice_crossing | S-A 6720 warning (960) |
| hn.crossing_one_onset-two_voice-k00maj-0084 | vl.voice_crossing | U-L 2400 warning (480) |
| hn.crossing_one_onset-two_voice-k03maj-0090 | vl.voice_crossing | U-L 960 warning (480) |
| cd.pac_appoggiatura-pop-k04min-0201 | vl.unresolved_leading_tone | M 960 info; M 4800 info |
| hn.cadence_v_departure-pop-k03maj-0210 | vl.unresolved_leading_tone | M 4800 info |
| hn.contrary_octaves-pop-k03min-0043 | vl.unresolved_leading_tone | M 2880 info |
| hn.hidden_inner-pop-k05min-0071 | vl.unresolved_leading_tone | M 2880 info |
| hn.hidden_upper_step-pop-k03maj-0066 | vl.unresolved_leading_tone | M 2880 info; M 5760 info |
| hn.lt_line_ends-pop-k02maj-0160 | vl.unresolved_leading_tone | M 5760 info |
| hn.lt_non_dominant-pop-k07maj-0163 | vl.unresolved_leading_tone | M 5760 info |
| hn.range_on_bound-chorale-k03min-0139 | vl.unresolved_leading_tone | A 4800 warning |
| hn.seventh_held_chord_tone-chorale-k00maj-0180 | vl.unresolved_leading_tone | T 3840 warning |
| hn.seventh_held_chord_tone-chorale-k01min-0183 | vl.unresolved_leading_tone | A 960 warning |
| hn.seventh_held_chord_tone-chorale-k03maj-0186 | vl.unresolved_leading_tone | S 3840 warning |
| hn.spacing_bass_pair-pop-k05min-0119 | vl.unresolved_leading_tone | M 5760 info |
| hn.spacing_exact_octave-pop-k03maj-0114 | vl.unresolved_leading_tone | M 960 info; M 5760 info |
| hn.spacing_exact_octave-pop-k05maj-0118 | vl.unresolved_leading_tone | M 2880 info |
| hn.seventh_held_chord_tone-chorale-k04min-0189 | vl.unresolved_seventh | A 2880 warning |

### Edge Cases

- A label fix that the reference no longer disagrees with is stale: the stale-entry check of the reference test keeps
  refusing a known defect that agrees with its label, so the list cannot hide a fixed defect.
- The amendment changes no rule and no checker: the reference output for every version 1 and version 2 passage is
  unchanged (reference version stays 2).
- Two inner-voice passages (`hn.seventh_held_chord_tone-chorale-k00maj-0180` tenor B3 -> G3,
  `-k01min-0183` alto B#3 -> G#3) leave the leading tone for degree 5 one chord early. The adjudication applied V8
  item 2 and found no inner-voice exception (TD 9 step 4 defines r only through the replaced step 3). The labels follow
  the adjudication; the question is recorded for the research recheck (FR-008) and changes nothing here.
- The holdout and any test split are never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A version 2 amendment file `docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2-amendment-1.md`
  (amendment A1) MUST resolve the V6 contradiction without editing the frozen version 2 file: it states that the last
  sentence of V6 refers to the version 1 label of `hn.crossing_one_onset` (frozen in the version 1 fixtures) and that
  under version 2 a maximal run whose pair stays inverted for at least one beat is a finding even with one inverted
  onset. It names every relabelled passage and the deciding sentence, and changes no rule.
- **FR-002**: The version 2 definitions file, its sha256, every version 1 file and the version 1 manifest MUST stay
  byte-identical.
- **FR-003**: The version 2 fixture generator (`validity.py theory write-v2`) MUST write the corrected labels of the
  21 passages from an explicit table of constructed findings (rule, voices, tick, severity, evidence) with change id
  `A1` added to their `changes`, and remove the corrected rule from their `expected_absent`.
- **FR-004**: The version 2 manifest MUST record the amendment path and sha256; `theory check-v2` MUST report a
  manifest whose amendment sha256 differs from the file, and its self-test MUST plant that defect.
- **FR-005**: `KNOWN_LABEL_DEFECTS[2]` of the reference test MUST be empty; the reference (`theory_reference.py`) MUST
  stay unchanged; the protocol MUST get a change-log entry for MG-882, dispositions of rows B1 and B2 (fixed by
  MG-882) and a regenerated frozen-hash block.
- **FR-006**: `test_theory_reference.py dev` MUST report 0 mismatches and 0 known label defects for version 2, and the
  version 1 counts MUST be unchanged (415 passages, 0 mismatches).
- **FR-007**: The pins manifest MUST carry the regenerated version 2 file hashes (`cmake -DCLASS=pins -P
  cmake/goldens_update.cmake`).
- **FR-008**: A research recheck of the corrected labels and of the V6 reading is required before the freeze is final;
  this feature records the request (in the amendment, status `research recheck pending`) and leaves the recheck task
  open in tasks.md. The two inner-voice passages of the edge cases are named in the request.

### Key Entities

- **Amendment A1**: a dated, versioned clarification of definitions version 2; it binds readers of version 2 like the
  version 2 text and never changes a rule.
- **Label fix**: one passage, its corrected rule, its findings and the deciding sentence of V6 or V8.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The reference agrees with all 158 version 2 labels: 0 mismatches and 0 excluded known label defects.
- **SC-002**: 21 label files change; the other 137 version 2 label files, all 158 notes files and every version 1
  file are byte-identical.
- **SC-003**: Read together, V6 and amendment A1 give one verdict for every crossing passage (no internal
  contradiction): no sentence of either text calls a version 2 passage whose pair stays inverted for at least one beat
  a negative.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_theory_reference|governance\.r6_theory_reference_frozen|governance\.r6_theory_reference_selftest|governance\.r6_theory_definitions_v2|core\.r6_theory_fixtures_v2_load)$"`
  passes.

## Assumptions

- Reversible lead decision: an amendment file instead of a version 3. No frozen sentence changes meaning for the
  rule; the contradiction is resolved by fixing which label the sentence describes, so the version 2 sha256 carried by
  every version 2 label, the reference and the coming MG-877 checkers stays valid. If research prefers a version 3,
  the amendment text becomes its change note.
- Labels follow the MG-875 adjudication (text decides). MG-877 (product checkers) and MG-885 are out of scope.
- No product C++ changes; no native build is needed beyond the full Release suite at the end.
