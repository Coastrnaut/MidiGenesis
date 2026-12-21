# Feature Specification: Critique check shows its source facts, cited results and error rates

**Feature Branch**: `feat/g-critique-4`

**Created**: 2026-12-21

**Status**: Draft

**Input**: MG-2705, the part MG-747 left open: show the source fact and bars on the critique screen; count cited and
uncited tool-result ids; measure the checker's false accept, false reject and abstain rates; pin the label of an audio
production claim (reverb); keep the checks read-only to AI roles.

## Context

MG-747 splits a critique into statements and labels each one supported, contradicted, unsupported or not checkable. A
reader sees the label but has to look up the measured fact behind it, and nobody can see how often the checker itself is
wrong. This feature adds both views. It changes no label and no existing result.

Four parts named in the ledger record already exist as their own features and are not built again: the stored critique
subset (MG-672), the counterfactual harness (MG-748), the consistency check (MG-749) and the labelled statement set
(MG-701). The error rates here are measured on the MG-701 set.

## Clarifications

### Session 2026-12-21

Answered with documented defaults (all reversible lead decisions; no person was asked).

- Q: Is the source view part of the default result? → A: No, it is asked for, so stored results and goldens stay as they are.
- Q: How does a statement cite a tool result? → A: By the recorded id as a whole word, or as `[result:ID]`.
- Q: What is a statement with one known and one unknown id? → A: It counts as cited, and the unknown id is also listed and counted as unknown.
- Q: Which screen shows the fact? → A: The findings screen, in its existing details box; no new control.
- Q: Which "no release" number is reported? → A: The abstain rate; the check releases nothing by itself, so it has no separate no-release state.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the fact behind a label (Priority: P1)

A musician reads a checked critique and wants to know which measurement and which bars each label rests on.

**Why this priority**: a label without its source cannot be trusted or acted on.

**Independent Test**: check one critique with planted facts and read the source lines.

**Acceptance Scenarios**:

1. **Given** a statement about the hook in VERSE_1 and a located fact there, **When** sources are asked for, **Then** the
   statement's entry names the fact, its metric, its measured value, the section and the first and last bar.
2. **Given** a statement with no matching fact, **When** sources are asked for, **Then** the entry says that no fact was
   found and names no value or bars.
3. **Given** a recorded critic finding, **When** it is selected on the findings screen, **Then** the details box starts
   with a source line holding the metric, the measured and typical value and the bars.
4. **Given** sources are not asked for, **When** the same critique is checked, **Then** the result is byte-identical to
   the MG-747 result.

### User Story 2 - Count the statements that cite no result (Priority: P2)

A reviewer wants to know which statements of a tool-using critic name a recorded tool result.

**Why this priority**: an uncited statement may be a guess; the count shows how much of a critique rests on results.

**Independent Test**: check a critique with a list of recorded result ids.

**Acceptance Scenarios**:

1. **Given** three statements, one naming a recorded id, one naming an id that was never recorded and one naming none,
   **When** the recorded ids are given, **Then** the counts are 1 cited, 1 unknown and 1 uncited, and each statement's
   entry lists its ids.
2. **Given** a recorded id `r1` and a statement naming `r10`, **When** checked, **Then** `r1` is not counted as cited.

### User Story 3 - Know how often the checker is wrong (Priority: P2)

A researcher runs the checker on statements whose right label is known.

**Why this priority**: a checker whose errors are unknown cannot support a claim.

**Independent Test**: run the rates command on a small planted set and on the MG-701 set.

**Acceptance Scenarios**:

1. **Given** a planted set with one wrong statement accepted, one right statement rejected and one checkable statement
   left unanswered, **When** the rates are measured, **Then** each rate shows its count, its total and the statement ids.
2. **Given** a set without any wrong statement, **When** measured, **Then** the false accept rate is shown as not
   available, never as 0.
3. **Given** the MG-701 set, **When** measured, **Then** the counts equal the committed MG-741 validation report.

### User Story 4 - A reverb claim gets a clear label (Priority: P3)

A critique says "the reverb is 0.4". A MIDI score holds no reverb measurement.

**Why this priority**: it is a common kind of claim in free critique text and its label was never tested.

**Independent Test**: check planted production claims.

**Acceptance Scenarios**:

1. **Given** a production claim with a number, **When** checked, **Then** the label is `unsupported` with reason
   `unknown_metric`, and its source entry says that a score cannot show audio production.
2. **Given** a production claim that only states taste, **When** checked, **Then** the label stays `not_checkable`.

### Edge Cases

- An empty critique gives an empty source list and zero counts.
- A result-id list with a duplicate, an empty id or an id outside letters, digits, `_`, `-`, `.` and `:` is refused.
- A labelled statement whose song has no facts, or whose label is unknown, is refused with its line number.
- A labelled text that splits into several statements takes the most serious label.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: On request the check MUST list, per statement, the fact id, metric, measured value, section, first and last
  bar and one plain sentence; missing parts are left out, never guessed. Bars are
  the bars of the section the fact was measured in; a fact about the whole song names no bars and the sentence says "whole song".
- **FR-002**: On request with a list of recorded result ids the check MUST count cited, uncited and unknown statements and
  list each statement's cited and unknown ids. Ids match as whole words. An unknown id is one written as `[result:ID]`
  that is not in the list. A statement with both kinds counts as cited and its unknown id is still counted.
- **FR-003**: Without either request the result MUST stay byte-identical to MG-747.
- **FR-004**: The command line and the tool interface MUST give the same source and citation content for the same input.
- **FR-005**: The findings screen MUST show the source line of the selected finding before its caveats. A finding without
  recorded values MUST say so.
- **FR-006**: The rates command MUST report false accept (a contradicted or unsupported statement labelled supported),
  false reject (a supported statement labelled contradicted or unsupported) and abstain (a checkable statement labelled
  not checkable), each as count, total, rate and statement ids, plus the full label table.
- **FR-007**: A rate whose total is 0 MUST be shown as not available.
- **FR-008**: A production claim with a number MUST be labelled `unsupported` / `unknown_metric`; its source entry MUST
  carry the reason `outside_the_score`.
- **FR-009**: AI roles MUST reach the check only as a read-only tool. No role tool may offer the rates, the labelled set
  or a way to change a label.
- **FR-010**: Everything runs offline, stores nothing and changes no song. The rates text MUST say that they describe
  the checker on the given set, not musical quality.

### Key Entities

- **Source entry**: statement number, label, fact and place, one sentence.
- **Citation counts**: cited, uncited and unknown statements with their ids.
- **Error rates**: false accept, false reject and abstain on one labelled set.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every statement matched to a fact shows that fact's value and place; none shows a place the facts lack.
- **SC-002**: The existing MG-747 results stay byte-identical, with 0 changed bytes.
- **SC-003**: On the 600 labelled statements the three error counts equal the committed validation report.
- **SC-004**: Each planted fault (a wrong bar, a part-word id, a rate of 0 for an empty total, a writable tool) fails a
  test.

## Assumptions

- Recorded result ids come from the caller; this feature does not read stored transcripts.
- The label of a production claim stays `unsupported`, the stricter reading: it is marked for the reader instead of
  passing unmarked. This is a reversible choice.
- The error rates on template statements are cleaner than on free text; the output says which set was used.
