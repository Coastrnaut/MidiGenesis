# Feature Specification: MG-471 Provenance badges

**Feature Branch**: `471-mg-471-provenance-badges`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-471 Provenance badges: Show user, Claude, Qwen or algorithmic authorship with model/version when known. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No mock or replay labeled as actual model. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-470. A badge is derived only from durable records: for a stored
candidate, the MG-455 proposal detail (provider profile, model label, mock flag - the shared provenance model, reused,
not copied) and the provider audit rows linked to its result (MG-490: provider kind "claude" / "local-compatible" /
"mock", provider name, mock flag; replays of a recorded session carry names starting "replay:"); for a song version, its
recorded author ("user", "agent:<role>", "system"). Badges are shown on MG-468 task cards (last result) and MG-470
proposal markers' details, and in a small reusable badge widget. Nothing is written or sent.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): recommended options taken as documented reversible defaults, not owner
approvals. No owner blocker found.

- Q: Where do the linked audit rows come from, and is the provenance lookup duplicated? → A: The MG-455 proposal detail already collects the audit rows linked to the candidate record, patch, version content and result hashes; it is extended to keep those rows as structured records next to its text lines, and badges read them from the detail (one lookup, no copy).
- Q: How is a replay recognised? → A: A linked audit row whose provider name starts with "replay:" (the MG-180 replay provider's naming); replay wins over every other kind and never shows a model.
- Q: When is a result "Qwen" rather than "local model"? → A: Only when a linked, non-mock audit row is of kind local-compatible and the recorded model label contains "qwen" (case-insensitive); never inferred from the endpoint or profile.
- Q: How is the version split from a model label? → A: A trailing "-YYYYMMDD" or "-YYYY-MM-DD", or a suffix after the last "@" or ":", is the version; otherwise the whole label is the model and the version is "not recorded".
- Q: Which badge does a song version authored by an agent get? → A: Its revision author names only the role, so it is "unknown provider" with that role until the candidate record is consulted; a version by "user" is "person", by "system" is "system".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Who made this music (Priority: P1)

Each stored result shows a badge: "person", "Claude", "Qwen", "local model", "algorithmic" (native engine), with the
recorded model label and version when known (for example "Claude - model claude-x, version 20250929"), or "model not
recorded". The badge has a symbol, a word and a colour.

**Why this priority**: Transparent authorship, human-AI guideline on explanation (S842) and provenance labelling (S845).

**Independent Test**: For fixtures of each kind, the badge kind, model and version equal the stored records.

**Acceptance Scenarios**:

1. **Given** a candidate stored offline, **Then** its badge is "algorithmic - native algorithms (no model)".
2. **Given** a candidate linked to a Claude audit row with model label "claude-sonnet-4-5-20250929", **Then** the badge is "Claude" with model "claude-sonnet-4-5" and version "20250929".
3. **Given** a local-compatible audit row with model "qwen/qwen3.8-27b", **Then** the badge is "Qwen" with that model.
4. **Given** a version authored by "user", **Then** the badge is "person".

---

### User Story 2 - Mocks and replays are never shown as models (Priority: P1)

A result produced by a scripted mock provider is "mock - scripted test result, not a real model"; a result produced by
replaying a recorded session is "replay - recorded answer replayed, not a new model call". Neither ever shows a model
name as if a model had produced it, even when the record carries a model label.

**Why this priority**: The acceptance and constitution V.

**Independent Test**: Mock and replay fixtures with model labels set never produce a "Claude", "Qwen" or "local model"
badge and never put the model label in the badge text.

### Edge Cases

- Provider kind unknown or no audit row for a provider candidate: "unknown provider" with the profile id; model shown only if recorded and not mock.
- Audit rows that disagree (one mock, one real) for the same result: mock wins (never upgrade to a real model).
- Local-compatible model label without "qwen": "local model" (never guessed as Qwen).
- Unreadable candidate: the error is named; no badge is invented.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Badges MUST be derived from the MG-455 proposal detail and the linked provider audit rows, or from a version's author label; no other source.
- **FR-002**: Kinds MUST be person, Claude, Qwen, local model, algorithmic, mock, replay, unknown provider, system.
- **FR-003**: Claude requires a linked audit row of kind "claude" that is not mock; Qwen requires kind "local-compatible", not mock, and a model label containing "qwen"; other local-compatible -> local model.
- **FR-004**: Any mock flag (candidate or linked audit row) MUST give mock; a provider name starting "replay:" MUST give replay; mock and replay badges MUST NOT carry a model name.
- **FR-005**: The model label and version MUST be shown when recorded (version split from a trailing date or "@"/":" suffix), else "model not recorded".
- **FR-006**: Badges MUST carry word + symbol + theme token colour; accessible text equals the badge text.
- **FR-007**: Task cards (last result) and proposal marker details MUST include the badge text.
- **FR-008**: Reading MUST NOT write or send anything.

### Key Entities

- **Provenance badge**: kind, role, model, version, profile, evidence (which records), text, short text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture badges match the stored records.
- **SC-002**: 0 mock or replay fixtures produce a real-model badge or show a model label.
- **SC-003**: Zero writes and network attempts.

## Assumptions

- "Qwen" is named only from a recorded model label (owner's tested local model, OD-5), never guessed from the endpoint.
- The badge widget is reusable; docking into the shell is the shell owner's seam.

## Non-goals

- Verifying that a provider really served the named model (only records are shown); editing provenance.
