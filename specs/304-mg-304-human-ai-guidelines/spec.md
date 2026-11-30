# Feature Specification: MG-304 Human-AI guidelines

**Feature Branch**: `304-mg-304-human-ai-guidelines`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-304 Human-AI guidelines: Map all 18 Amershi et al. CHI 2019 guidelines (and the Microsoft HAX Toolkit presentation of them) to MidiGenesis Studio 2.0 product requirements and non-goals. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Traceability matrix with evidence, failure cases and tests."

## Clarifications

### Session 2026-11-30

Answered autonomously with documented, reversible defaults (Round 3 agent rule); no owner approval is implied.

- Q: What must back a row whose status says the guideline is already partially present in the baseline? → A: A repository path that exists (e.g. a src/ file or an existing guide) named in the row; the checker verifies the path exists. Otherwise the status is "planned".
- Q: May a guideline be marked "not applicable" to an offline composition tool? → A: No; every row states an adaptation or an explicit non-goal with a reason (e.g. G13 learning from behaviour becomes explicit, user-visible preferences only).
- Q: How is each row tied to its source? → A: Every row cites S310 (paper, Table 1) and S311 (HAX Toolkit library entry); additional rows may cite S312 (HAX design patterns).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Designer traces every guideline to a requirement (Priority: P1)

A Studio 2.0 designer or engineer starting a Round 3 feature (workspace, orchestration, piano roll, composer)
opens the human-AI guideline note and finds, for each of the 18 published guidelines, the MidiGenesis
requirement it implies, what is deliberately out of scope, the concrete way the product could violate it,
the test that would detect the violation and the downstream feature IDs that own it.

**Why this priority**: Without the matrix the guidelines remain an ornamental bibliography; the AutoCreator
requires research to yield decisions.

**Independent Test**: Open the note and confirm 18 rows G1..G18, each with all columns filled and at least one
downstream feature ID in MG-302..MG-581.

**Acceptance Scenarios**:

1. **Given** the note, **When** a reader looks up G9 (efficient correction), **Then** the row states a
   requirement (e.g. reject/revise/undo of an AI proposal), a non-goal, a failure case and a test.
2. **Given** a guideline that only partly applies to an offline desktop composition tool (e.g. G5 social
   norms, G13 learning from behaviour), **When** the reader reads the row, **Then** the adaptation or
   non-goal is explicit and justified rather than omitted.

### User Story 2 - Reviewer verifies provenance (Priority: P2)

A lead or reviewer checks that the guideline wording and the method/limits of the source were read from the
primary or official source, with access date, exact section and verification level, and that every source ID
cited in the note exists in the shared research register.

**Why this priority**: Research claims must be verifiable and honest about what was read.

**Independent Test**: Run the offline checker; it fails if a cited source ID is missing from the register,
lacks the Round 3 fields (exact section, paraphrase, method, limits, design hypothesis, alternatives, test,
feature IDs) or does not list MG-304.

**Acceptance Scenarios**:

1. **Given** the committed note and register, **When** the checker runs, **Then** it passes and reports
   18/18 guidelines traced.
2. **Given** a copy of the note with one guideline row removed or a column blank, **When** the checker runs,
   **Then** it fails naming the guideline.

### User Story 3 - Nobody mistakes design intent for user evidence (Priority: P3)

A reader of the note can tell that the matrix records design hypotheses and planned tests, not observed
MidiGenesis user behaviour, and the checker rejects wording that claims observed user results.

**Why this priority**: The constitution forbids reporting human evidence that was not gathered.

**Independent Test**: Insert a phrase such as "our users preferred" into a copy; the checker fails.

**Acceptance Scenarios**:

1. **Given** a copy with an observed-user claim, **When** the checker runs, **Then** it fails with the phrase.

### Edge Cases

- Guideline phase grouping is shown in the paper (Table 1) but not on the fetched HAX pages: record the
  locator honestly per source.
- The ACM publisher page refused automated access: the verification level must reflect the author-hosted
  full text actually read, not the publisher page.
- A guideline maps to several features or to a not-yet-implemented feature: list all owners; status stays
  "planned", never "met".
- Guidelines that conflict (the paper notes trade-offs such as G13 vs G16): the note records the trade-off.
- A downstream feature ID outside MG-302..MG-581 or a malformed ID: checker fails.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The note MUST contain a traceability matrix with exactly one row for each guideline G1..G18,
  using the published guideline title and phase (Initially, During interaction, When wrong, Over time).
- **FR-002**: Each row MUST state a MidiGenesis requirement, a non-goal or explicit adaptation, at least one
  failure case, at least one test (automated or owner walkthrough, labelled), and downstream feature IDs.
- **FR-003**: Each row MUST carry a status of "planned" or "partially present (baseline)"; a
  "partially present" row MUST name an existing repository path as baseline evidence; no row may claim
  the guideline is satisfied by observed user evidence, and no row may be marked "not applicable".
- **FR-010**: Every row MUST cite S310 and S311.
- **FR-004**: The note MUST record the source method (how the guidelines were derived and evaluated) and its
  stated limitations, paraphrased, with source IDs.
- **FR-005**: Sources MUST use IDs from S310..S349, be added to the machine-readable register and the Markdown
  register, and carry access date, exact section, paraphrase, method, limitations, design hypothesis,
  alternatives, test and feature IDs.
- **FR-006**: The shared register check MUST accept Round 3 feature IDs (MG-302..MG-581) as informed features
  without weakening the existing Round 2 coverage rules.
- **FR-007**: An offline checker registered in the project test suite MUST validate structure, the 18 rows,
  non-empty columns, feature ID format/range, cited source existence and MG-304 linkage, and reject
  observed-user-evidence phrasing; a negative self-test MUST prove each defect is detected.
- **FR-008**: The note MUST state the non-goals of the feature itself (no new UI code, no user study, no
  conformance claim).
- **FR-009**: The note MUST record known trade-offs between guidelines relevant to MidiGenesis.

### Non-functional Requirements

- **NFR-001**: The checker runs offline in under 10 seconds and needs no network access or third-party packages.
- **NFR-002**: Paraphrase only; no copied text beyond guideline titles; no PDFs committed.

### Key Entities

- **Guideline row**: guideline ID, title, phase, requirement, non-goal, failure case, test, owning features,
  status, source IDs.
- **Research source**: register entry S3xx with the Round 3 fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 18 of 18 guidelines traced with all columns filled.
- **SC-002**: 100% of cited source IDs resolve in the register and list MG-304.
- **SC-003**: The negative self-test detects every seeded defect class (missing row, blank cell, bad feature
  ID, unknown source, observed-evidence wording).
- **SC-004**: Every downstream feature ID referenced lies in MG-302..MG-581.

## Assumptions

- The phase grouping and the method details come from the author-hosted CHI 2019 full text; the HAX Toolkit
  pages supply the current titles/descriptions.
- Downstream ownership is a planning mapping for the lead; owners may refine it in their own specs.
- No participant study is in scope (owner decision); tests are automated checks or owner walkthroughs,
  labelled as such.
- Dependency MG-303 (task analysis) may run in parallel; journey names follow the AutoCreator section 4/6
  wording until MG-303 lands.
