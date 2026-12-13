# Feature Specification: The benchmark's "accepted" count says what it counts

**Feature Branch**: `feat/b1000-evidence-1` (ledger id MG-1909)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1909 AC-5: the bench field now named accepted is renamed, or documented, so it is clear
it counts refinement proposals."

## Background

Each cell of the comparative benchmark report has a number called `accepted`. It counts the refinement proposals that
the search kept. A reader can easily take it for accepted songs. The same report uses `accepted` a second time, as a
yes/no value for one checked plan answer. The recorded report of 30 November and every later report use these names.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible decisions, nobody was asked).

- Q: Rename the field or document it? → A: Document it. The acceptance text allows both. A new name would either break
  the recorded reports or need two names for one value for ever.
- Q: Where does the explanation go? → A: In the hand-written document beside the recorded report, and beside both fields
  where they are defined. The report itself stays byte for byte as it is.
- Q: Is the round 6 bench report covered? → A: No. It is another report with another layout.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader knows what "accepted" means (Priority: P1)

A researcher opens the benchmark document, sees `accepted` in the data file and reads in one sentence what it counts.

**Why this priority**: it is the whole feature.

**Independent Test**: CTest `docs.bench_field_name`.

**Acceptance Scenarios**:

1. **Given** the benchmark document, **When** a person looks up `accepted`, **Then** it says that the number counts kept
   refinement proposals and is not a number of accepted songs.
2. **Given** the same document, **When** a person looks up the yes/no value in `turns`, **Then** it says that the value
   means this plan answer passed its checks.
3. **Given** a copy of the document without the sentence, **When** the check runs on it, **Then** it fails and names the
   document and the missing statement.

### Edge Cases

- The sentence is wrapped over two lines: the check still finds it.
- The document is missing: the check fails, it does not pass.
- Arms without refinement report 0: the document says so.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The benchmark document MUST state that `accepted` in a cell counts refinement proposals the search kept,
  that it is not a number of songs, and that arms without refinement have 0.
- **FR-002**: The document MUST state that `accepted` inside `turns` is a yes/no value for one checked plan answer.
- **FR-003**: Both fields MUST carry the same explanation where they are defined in the code.
- **FR-004**: A check MUST fail when FR-001 or FR-002 is not met, naming the document and the missing statement.
- **FR-005**: No field name, report version or recorded report file may change.

## Success Criteria *(mandatory)*

- **SC-001**: A reader finds the meaning of both `accepted` values in one place, in at most three sentences.
- **SC-002**: Zero recorded report files differ from before.
- **SC-003**: Removing either statement from the document is detected every time.

## Assumptions

- The document `docs/lab/engineering/benchmarks/round2-comparative-tuning.md` is hand-written and not generated.
- No provider is contacted and nothing is run again.
