# Feature Specification: MG-310 User mental model

**Feature Branch**: `worktree-agent-ac0778c3a71955abc` (spec directory `310-mg-310-user-mental-model`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-310 User mental model: Define terms song, draft, accepted, version, branch, alternative, proposal, candidate, role, provider, session, task, revision and the save states saved/saving/failed. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Plain language glossary and consistent labels, test with sample workflows that use only glossary terms. Executable checker for label consistency across docs/round3/ux/*.md. Preserve existing functionality and approved Round 3 decisions."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: Where are the glossary and its machine-readable form? → A: `docs/round3/ux/glossary.md` (human-readable, the checker parses it) with one `### <Term>` section per term containing bullet fields `Label:`, `Definition:`, `Not:`, `Avoid:`, `Related:`; plus a "Today's label" mapping table and a "Sample workflows" section with `#### Workflow N` subsections.
- Q: What counts as a "label context" for the avoided-word scan? → A: (a) text inside double quotes, (b) the Discovery path column of the capability map, (c) table cells in the header/state tables, (d) every line of the Sample workflows section. Exempt: code spans, the glossary's own Avoid/Not lines, the "Today's label" column, the capability map's Current location column, and lines starting with "Today:".
- Q: How are avoided words matched? → A: case-insensitive whole-word match including simple plural/verb forms listed explicitly in the glossary Avoid field (e.g. "suggestion, suggestions, suggest, suggests"). No stemming.
- Q: Which avoided words? → A: the glossary Avoid fields are the single source; the checker reads them, so adding a synonym only requires editing the glossary.
- Q: What is the definition length limit? → A: 40 words; definitions must not contain another avoided word.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One plain word per idea (Priority: P1)

A musician sees words like song, version, draft, proposal and role in the studio. Each word means one thing,
is explained in one or two plain sentences, and is never swapped for a synonym elsewhere (for example the studio
never calls a proposal a "suggestion" on one screen and a "patch" on another).

**Why this priority**: Consistent language is the basis for every later screen, message and help text; mismatched
words break the user's model of what is saved, what is accepted and who changed what.

**Independent Test**: run the glossary checker; it verifies that every required term is defined with a plain
definition, a UI label and a list of words to avoid, and that no avoided word appears as a label in any
docs/round3/ux document.

**Acceptance Scenarios**:

1. **Given** the glossary, **When** the checker runs, **Then** all required terms (song, draft, accepted, version, branch, alternative, proposal, candidate, role, provider, session, task, revision, saved, saving, not saved, save failed) are present with definition, label and avoid list.
2. **Given** a UX document labels something "Suggestion", **When** the checker runs, **Then** it fails and names the file, line and the canonical term (proposal).
3. **Given** a definition longer than the limit or using another undefined jargon word, **When** the checker runs, **Then** it fails.

---

### User Story 2 - Sample workflows prove the words are enough (Priority: P1)

Sample workflows (first song, revise a section, compare alternatives, recover after a crash, work offline, use a
provider for one role) are written using only glossary terms, so a reader can follow them without other jargon.

**Independent Test**: the checker requires at least six sample workflows; every bold term in a workflow is a
glossary term, every workflow uses at least three glossary terms, and no avoided synonym appears anywhere inside
the workflow section.

**Acceptance Scenarios**:

1. **Given** a workflow that says "the agent suggests a patch", **When** the checker runs, **Then** it fails for "agent", "suggests" and "patch".

---

### User Story 3 - Relationships are clear (Priority: P2)

The user can understand how the words relate: a song has versions; a version is on a branch; a session runs tasks
for roles using providers; tasks produce candidates; a candidate offered for review is a proposal; accepting a
proposal makes a new revision; drafts are not yet accepted.

**Independent Test**: the glossary includes a relationship section that mentions every required term at least once.

### Edge Cases

- A term that is also a common word (for example "task" or "version") is used in ordinary prose: only label contexts and workflows are checked strictly; prose is checked for avoided synonyms only.
- Current UI names that differ from the glossary (for example "Composer session", "Variations", "Jobs") are recorded in a mapping table "today's label -> Studio 2.0 label"; quoting today's label in that table or in the capability map's "Current location" column is allowed.
- Save states must never be merged: "Saved" is only shown after the durable save completes (MG-313 enforces examples).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A glossary MUST define each required term with: label (as shown in the studio), plain definition (at most 40 words), what it is not (common confusion), words to avoid, and related terms.
- **FR-002**: Save states MUST be defined as exactly four labels: Saved, Saving, Not saved, Save failed.
- **FR-003**: The glossary MUST map today's studio labels to Studio 2.0 labels for every renamed concept.
- **FR-004**: At least six sample workflows MUST be written using only glossary terms for concepts.
- **FR-005**: An executable checker MUST verify FR-001..FR-004 and scan every docs/round3/ux/*.md file for avoided words used as labels (quoted strings, table label cells, discovery paths) and fail with file and line.
- **FR-006**: The checker MUST have a negative self-test covering each defect class.
- **FR-007**: Definitions MUST NOT claim behaviour the studio does not have; future behaviour is labelled "Studio 2.0" and today's behaviour "today".
- **FR-008**: Each design decision MUST cite a verified source in S380..S399 or an approved Round 3 decision.
- **FR-009**: The glossary MUST also define the supporting terms lock and uncertain (the latter in coordination with MG-313), in the same format; they are not counted in the 17 required terms.
- **FR-010**: The provider definition MUST state that nothing is sent without consent, that offline (native algorithms) is a provider choice, and that a local endpoint may still forward data elsewhere.

### Key Entities

- **Glossary term**: label, definition, not-to-confuse-with, avoid words, related terms.
- **Label mapping**: today's label, Studio 2.0 label, reason.
- **Sample workflow**: title, persona (newcomer or experienced), numbered steps.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 17 of 17 required terms defined with all fields.
- **SC-002**: 0 avoided words used as labels across docs/round3/ux.
- **SC-003**: 6 or more sample workflows, each using at least 3 glossary terms and 0 avoided words.
- **SC-004**: Negative self-test detects 100% of seeded defect classes.

## Assumptions

- The glossary is a design artifact; no GUI strings change in this feature (later features adopt the labels).
- No participant study validates comprehension (owner decision); the workflows are a consistency test, not a comprehension test.
- Divergence: MG-302/MG-303 (inventory, task analysis) run concurrently; the label mapping uses today's labels read from the source and the MG-309 capability map, with a hook to verify against MG-302 when merged.
