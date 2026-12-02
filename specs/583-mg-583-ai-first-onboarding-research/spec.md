# Feature Specification: MG-583 AI-first onboarding research

**Feature Branch**: `583-mg-583-ai-first-onboarding-research`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-583 AI-first onboarding research: Research first-run onboarding, AI connection flows, tabbed workspaces and progressive disclosure in creative tools and AI assistants (official docs and HCI literature). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Each design decision traced to a recorded source with limits; no fabricated user research. Preserve existing functionality and approved Round 3 decisions."

**Dependency and divergence**: Depends on MG-582 (Round 4 bootstrap), which runs in parallel. At the time of writing
the ledger and `scripts/speckit_feature.py` do not know Round 4 IDs yet (the binder raised `StopIteration` for MG-583),
so this directory was created by the speckit-specify workflow through `.specify/scripts/python/create_new_feature.py
--number 583` and `.specify/feature.json` points at it. The register checkers (`scripts/research_check.py`,
`scripts/research_review_check.py`) accept only three-digit source IDs and features up to MG-581; this feature extends
them, consistently, to the lead-assigned range S990..S1009 (four-digit IDs) and to Round 4 features MG-582..MG-610. If
MG-582 changes the same lines, the lead merges keeping both.

**Owner decisions (2026-12-01)** that this research turns into design decisions (they are inputs, not findings):

- OD-R4-1: offer an LLM by default, with an announced offline fallback.
- OD-R4-2: connect Claude by pasting an API key; the newest Opus and every parameter are chosen automatically.
- OD-R4-3: auto-detect a running LM Studio.
- OD-R4-4: nothing hidden behind View > Panels.
- OD-R4-5: a main Studio tab plus a Panels tab where every panel is anchored, switchable in one step.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: Where do the new checker and its CTest live, given Round 3 research tests use the `research.` prefix? → A: The lead named the test `docs.round4_research_mg583`; a new `scripts/round4_research_check.py` (feature table keyed by ID so MG-584+ can reuse it) plus a negative self-test `docs.round4_research_negative`, registered in a new `tests/round4_research.cmake` included next to the Round 3 one.
- Q: Which source IDs may decisions cite? → A: New IDs S990..S1009 and any already registered source (reuse, e.g. HAX S-IDs); every cited ID must exist in sources.json; at least 15 decisions and at least 15 of the new IDs cited.
- Q: How is "how verified" made checkable? → A: Each decision names a verification kind from a closed set (`test`, `checker`, `inspection`, `owner-review`) followed by a concrete artefact or owning-feature test; empty or other kinds fail.
- Q: How is the OD-R4-1 conflict with the Round 3 offline-default rule handled? → A: Recorded as a conflict owned by MG-585; this note proposes the design (consent before first connection, announced fallback) but changes no policy file.
- Q: What counts as fabricated user research for the checker? → A: Phrases asserting this project observed people ("our participants", "users told us", "in our study", "we interviewed", "usability test showed"); the note must contain a "No user research" statement.

## User Scenarios & Testing *(mandatory)*

The "users" of this feature are the people who build the Round 4 features (MG-584..MG-610) and the owner who reviews
them. The end-user journeys below are the design targets that the research informs; they are not observed behaviour.

### User Story 1 - Each Round 4 design decision has a recorded source with limits (Priority: P1)

A Round 4 implementer (information architecture, connection flow, palette, empty states) opens the research note and
finds, for every decision, the source ID, the decision, how it will be verified and the limits of the evidence.

**Why this priority**: The acceptance is "each design decision traced to a recorded source with limits".

**Independent Test**: The checker parses the decision table and fails when a row has no source, cites a source that
is not registered, has no verification method or no owning feature.

**Acceptance Scenarios**:

1. **Given** the note, **When** the checker runs, **Then** every decision row cites at least one registered source in S990..S1009 or an earlier registered source (for example the HAX guidelines), names a verification and at least one owning feature in MG-584..MG-610.
2. **Given** a row citing an unregistered ID, **When** the checker runs, **Then** it fails naming the row.

---

### User Story 2 - The seven topics and five owner decisions are covered (Priority: P1)

The owner reads the findings and sees each requested topic (first-run onboarding, AI connection from key to model,
tabbed and workspace layouts, command palettes, panel discoverability and progressive disclosure, guided empty
states, fallback and error states of AI features) and each owner decision mapped to at least one decision.

**Independent Test**: The checker requires a findings section per topic and at least one decision per topic and per
owner decision OD-R4-1..OD-R4-5.

**Acceptance Scenarios**:

1. **Given** the note with one topic section removed, **When** the checker runs, **Then** it fails naming the topic.
2. **Given** a note where OD-R4-3 has no decision, **When** the checker runs, **Then** it fails.

---

### User Story 3 - Parameter derivation sources for MG-588 and LM Studio detection are explicit (Priority: P2)

The MG-588 implementer finds which official API fields give the model list, newest model, context window and maximum
output, and which LM Studio endpoints list models and their loaded context length, with the limits of each.

**Independent Test**: The checker requires the Anthropic models API and LM Studio sources to be cited by the
connection decisions.

---

### User Story 4 - No fabricated user research (Priority: P1)

The note states that no participants were observed, no usability test was run, and that automation and document
reading are not user research. The checker rejects claims such as "users preferred" or "participants" attributed to
this project.

**Independent Test**: A mutation inserting "our participants preferred" fails the checker.

### Edge Cases

- A source page changes after the access date: the register records the access date and locator; the decision stays traceable to what was read.
- An official page cannot be fetched: the source is not registered; no claim is made from memory.
- Sources disagree (for example, tours versus contextual help): the note records the contradiction in the limits.
- A Round 3 decision conflicts with an owner decision (for example the Round 3 offline-default rule versus OD-R4-1): the note names the conflict and leaves resolution to MG-585 (policy amendment); it does not change Round 3 rules.
- Model metadata fields may not exist for every model or provider: the decision includes a fallback (conservative defaults, announced).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The note `docs/round4/research/onboarding-and-ia.md` MUST contain a findings section for each of the seven topics, a decision table and a limits section.
- **FR-002**: Each decision row MUST have: decision ID (`R4-D<nn>`), source IDs, decision, how verified, owning Round 4 features, topic and owner-decision tags.
- **FR-003**: Every cited source MUST be registered in `docs/research/sources.json` and `docs/research/source-register.md` with all register fields (title, author/org, date, URL, locator, paraphrased claim, method, limits, design hypothesis, alternatives, test, informs).
- **FR-004**: New sources MUST use only IDs S990..S999 and S1000..S1009; the register checkers MUST accept the four-digit range consistently and still reject malformed IDs.
- **FR-005**: Every new source MUST appear in the research-review source inventory with its verification level.
- **FR-006**: Existing registered sources (the Microsoft HAX guidelines and other Round 3 HCI sources) MUST be reused by ID, not re-registered.
- **FR-007**: An executable checker MUST be registered in CTest as `docs.round4_research_mg583` and verify structure, source IDs, decision table and traceability; a negative self-test MUST prove it rejects broken inputs.
- **FR-008**: Each owner decision OD-R4-1..OD-R4-5 MUST map to at least one decision row.
- **FR-009**: The note MUST state that it contains no user research and the checker MUST reject fabricated participant claims.
- **FR-011**: "How verified" MUST start with one of `test`, `checker`, `inspection`, `owner-review` followed by a concrete artefact.
- **FR-010**: Sources MUST be primary or official (vendor documentation, standards bodies, peer-reviewed papers, NN/g as named by the owner); fetches read-only; nothing downloaded into the repo.

### Non-functional Requirements

- **NFR-001**: The checker is offline, standard-library Python, runs in under 5 seconds and does not need a native build.
- **NFR-002**: No network access at test time; no provider is contacted.
- **NFR-003**: Existing register, review and Round 3 research checks keep passing.

### Non-goals

- No UI implementation, no change to the connection code, no policy change (MG-585 owns the policy amendment).
- No usability study, no participant data, no listening claims.
- No change to Round 3 decisions or records.

### Error states the research must cover

- No key or a rejected key; network unreachable; rate limit or overload; model not available; LM Studio not running or no model loaded; consent declined; budget exhausted; and the announced offline fallback in each case.

### Data ownership

- The note and register are project documentation (MIT). Paraphrases only; no copied text. No key text, e-mail addresses or user-profile paths.

### Key Entities

- **Source**: register entry (ID, fields above).
- **Decision**: row `R4-D<nn>` with sources, decision, verification, owners, topic, owner-decision tags.
- **Topic**: one of the seven research topics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of decision rows cite at least one registered source and name a verification and an owner.
- **SC-002**: All 7 topics and all 5 owner decisions are covered by at least one decision.
- **SC-003**: At least 15 new sources in S990..S1009, all with complete register fields and inventory rows.
- **SC-004**: The checker rejects every mutation of its negative self-test (0 failures).
- **SC-005**: Register, review and governance/docs/research CTest groups pass.

## Assumptions

- NN/g articles count as an owner-named authoritative source although they are practitioner research, not peer-reviewed; the limits say so.
- Model metadata fields are read from official documentation pages only, not by calling the API.
- Owning features are taken from `docs/round4/round4-plan.md` (MG-584..MG-610).
