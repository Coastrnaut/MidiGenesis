# Feature Specification: MG-613 Song craft research register

**Feature Branch**: `feat/mg-613-research-register` (warm slot 7; spec directory `613-mg-613-song-craft-research-register`)

**Created**: 2026-12-02

**Status**: Draft

**Input**: User description: "MG-613 Song craft research register: Carry the research lead's findings in docs/lab (literature, pilots P0 and P1, song trials, engine cookbook, prompt kit) into the source register and a Round 5 design note, tracing every Round 5 decision to a recorded source or lab measurement with its limits. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Every Round 5 feature cites at least one recorded source or lab measurement with limits; no fabricated listening or user research; checked by the research checker. Preserve existing functionality and approved Round 4 decisions."

**Dependency and divergence**: Depends on MG-612 (Round 5 tooling bootstrap), which runs in parallel and is not
recorded yet. The ledger has no Round 5 records, so `scripts/speckit_feature.py` bound this directory from the Round 5
plan entry (`docs/round5/round5-plan.md`, "MG-613"). `scripts/research_check.py` accepts features only up to MG-611;
MG-612 is extending its round scoping concurrently. This feature keeps that edit minimal (Round 5 IDs
MG-612..MG-643 allowed in `informs` and in the feature map) and puts its own checks in a separate script; if MG-612
changes the same lines, the lead merges keeping both.

## Clarifications

### Session 2026-12-03

Autonomous run (Round 5 agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where do the design note, checker and tests live? → A: Note `docs/round5/research/song-craft-register.md`;
  checker `scripts/round5_research_check.py` (separate from MG-612's `research_check.py` edits) with `--self-test`;
  CTests `docs.round5_research_mg613` and `docs.round5_research_negative` in a new `tests/round5_research.cmake`
  included next to the Round 4 one.
- Q: What counts as a "lab measurement" evidence item? → A: A backticked repository-relative path that exists under
  `docs/lab/`, `docs/round4/`, `docs/round5/` or `.autonomy/evidence/`; a path to a directory counts if it exists.
  Every row needs at least one evidence item, and every row's evidence must include at least one `docs/lab/` path or a
  registered source (so each decision traces to research, not only to plan text).
- Q: May rows cite sources registered before Round 5? → A: Yes (reuse, e.g. S032, S039, S120, S525, S745); they must
  exist in sources.json, but their `informs` lists are not changed (prior records preserved). Only S1100..S1149 must
  inform the features citing them.
- Q: What does the fabrication rule reject? → A: First-person claims of listening or human research ("we listened",
  "I listened", "our listening test", "our participants", "users told us", "in our study", "we interviewed", "we
  surveyed", "listeners preferred our"), plus a missing "No listening or user research" section.
- Q: What minimum numbers does the checker enforce? → A: 32/32 Round 5 rows; at least 20 new sources in S1100..S1149,
  each cited; at least 10 lab documents indexed; at least 3 limit bullets; self-test at least 10 mutations.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An engineer finds the evidence behind a Round 5 feature (Priority: P1)

An engineering agent starting any Round 5 feature (MG-612..MG-643) opens the Round 5 design note, finds the row for its
feature ID and reads the decision, the evidence (published sources by register ID, lab measurements by repository
path), the claim the evidence supports, its limits and the test that would show the decision holds.

**Why this priority**: Every Round 5 feature is derived from the research lead's lab work; without a traceable
evidence row each feature would re-read the lab folder and risk over-claiming what the lab measured.

**Independent Test**: For each of the 32 Round 5 IDs the checker finds exactly one matrix row with at least one
evidence item that resolves (a registered source ID or an existing repository path), plus non-empty claim, limit and
test cells.

**Acceptance Scenarios**:

1. **Given** the design note and the register, **When** the checker runs, **Then** it reports 32/32 Round 5 features
   covered and 0 defects.
2. **Given** a row whose evidence path does not exist or whose source ID is not registered, **When** the checker runs,
   **Then** it fails naming the feature and the unresolved item.
3. **Given** a Round 5 ID with no row, or a row with an empty limit, **When** the checker runs, **Then** it fails.

### User Story 2 - A reviewer checks published sources in the register (Priority: P2)

The lead or a reviewer reads each newly registered published source (IDs S1100..S1149 only) with its title, authors,
date, URL, exact section read, paraphrased claim, method, limits, design hypothesis, alternatives, test and the Round 5
features it informs, and confirms it was verified by a read-only fetch.

**Why this priority**: The lab literature review marks several claims as partly verified or unverified; the register
must carry only what was re-verified, at the level it was verified.

**Independent Test**: `python -I scripts/research_check.py` passes; every new source in S1100..S1149 is cited by the
design note and its `informs` list matches the feature map.

**Acceptance Scenarios**:

1. **Given** a new source, **When** the register check runs, **Then** all required fields are present, the category
   and verification level are from the allowed sets, and the JSON and Markdown registers agree.
2. **Given** a lab-cited detail that could not be re-verified (for example a figure absent from the abstract page),
   **When** the source is registered, **Then** the claim omits that detail and the limits say so.

### User Story 3 - Nobody mistakes guard readings for listening (Priority: P3)

A reader of the note sees an explicit statement that no listening, user research or human study was done by this
feature, that lab numbers are symbolic guard readings, and that only the owner's blind listening judges quality.

**Why this priority**: The constitution and CLAUDE.md forbid fabricated listening and human evidence.

**Independent Test**: The checker fails when the "No listening or user research" section is missing or when a
fabrication phrase (for example "we listened", "listeners preferred our", "our participants") appears.

### Edge Cases

- A lab document is renamed or removed by the research lead: the checker fails on the stale path, naming it (research
  owns docs/lab; this feature never edits it).
- A Round 5 feature has no external literature (for example the build cache or the bootstrap): a repository record
  (docs/lab, docs/round4/handoff.md, .autonomy/evidence) with its limits is accepted as the evidence.
- A source ID outside S1100..S1149 is cited: allowed only if it already exists in the register (reuse); new entries
  outside the range fail the range rule.
- A source in the new range is registered but not cited by the note, or does not inform the features citing it: fail.
- Key-shaped strings or user-profile paths in the note: fail (repository hygiene).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The design note MUST have one traceability row per Round 5 feature MG-612..MG-643 (32 rows), each with
  feature ID, decision, evidence, claim, limit and test cells.
- **FR-002**: Every evidence item MUST be either a registered source ID or a repository path that exists (lab
  measurements are cited by path, never registered as published sources).
- **FR-003**: Every row MUST carry a non-empty limit and a non-empty test cell.
- **FR-004**: New published sources MUST use IDs S1100..S1149 only, each verified by one read-only fetch, with the
  exact section read, and MUST NOT include metadata that was not seen on the fetched page (no invented DOIs, pages or
  authors). "Verified by a read-only fetch" means the entry records the fetch date (`access_date`), the fetch itself
  (`verified_via`, naming the one read-only page fetch and its date), the page section actually read (`locator`, for
  example "Abstract") and the depth reached (`verification_level`, for example `abstract`); details beyond that
  section are not claimed.
- **FR-005**: Each new source MUST be cited by at least one row, and its `informs` list MUST include every Round 5
  feature whose row cites it; the feature map MUST list it for those features.
- **FR-006**: The note MUST contain a "No listening or user research" section and no sentence claiming this project
  observed or surveyed people or listened.
- **FR-007**: The note MUST index the lab documents it draws on (literature review, agenda, pilots P0 and P1, song
  trials 1 and 2, parameter sweep, engine cookbook, MCP trial, prompt kit, songwriter guide, production strategy,
  engineering plan) with each document's own limits.
- **FR-008**: An executable checker MUST enforce FR-001..FR-007 offline and MUST include a negative self-test that
  mutates a valid fixture and proves each rule rejects its mutation; both run as CTest `docs.*` tests.
- **FR-009**: `scripts/research_check.py` MUST accept Round 5 IDs in `informs` and the feature map with a minimal edit
  and keep every existing check unchanged.
- **FR-010**: Candidates that were fetched but not relied on, or could not be read, MUST be listed as excluded with a
  reason.
- **FR-011**: Rows for features that need owner decisions (MG-642 spend cap, MG-632 owner listening) MUST state the
  dependency as pending and MUST NOT imply an approval or a performed listening.
- **FR-012**: Existing register checks, `docs.*` and `governance.*` tests MUST keep passing (prior regression).

### Non-functional requirements

- **NFR-001**: Offline and standard library only; the checker never touches the network.
- **NFR-002**: No product behaviour, C++ or MGL change; no docs/lab edits; no ledger or CLAUDE.md edits.
- **NFR-003**: No copied text beyond one short quotation per source; claims paraphrased.

### Non-goals

- Implementing any Round 5 product change, measuring anything new, spending provider budget, or listening.
- Re-verifying lab measurements (they are cited as recorded, with the lab's own caveats).

### Key Entities

- **Traceability row**: feature ID, decision, evidence items (source IDs, repository paths), claim, limit, test.
- **Registered source**: register entry in S1100..S1149 with the fields required by the register checker.
- **Lab document**: a file under docs/lab owned by the research lead, cited by path.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 32 of 32 Round 5 features have a row whose evidence resolves, with limits and a test.
- **SC-002**: At least 20 new published sources in S1100..S1149 are registered and every one is cited.
- **SC-003**: The register check, the new checker and its negative self-test pass; the self-test rejects every
  mutation it applies (at least 10).
- **SC-004**: 0 fabricated listening or user-research statements.

## Assumptions

- The lab documents at the current main revision are the evidence base; numbers are quoted as the lab recorded them
  and are not re-measured by this feature. Risk: a lab number that is wrong or later revised by the research lead is
  carried into the note unchanged; mitigation: every row cites the lab path (so the checker fails if the document is
  moved or removed) and keeps the lab's own caveats in its limit cell, and the note states that lab numbers are
  symbolic guard readings, not quality judgements.
- Owner listening mentioned in the lab (first blind ratings, 1 of 3 decisive pairs agreeing with the metrics) is cited
  as the lab's record, not as new evidence from this feature.
- Repository records outside docs/lab (the Round 4 handoff, real-run evidence) count as lab-style evidence for
  features without literature.
