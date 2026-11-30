# Feature Specification: MG-220 Context compression

**Feature Branch**: `worktree-agent-ac14d72a933857341` (spec directory `220-mg-220-context-compression`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-220 Context compression: Summarize long compositions by motif, bar features and section anchors with exact-note retrieval. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: No loss of lock/reference IDs; bounded context. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic).

- Q: In which order are detail levels and optional classes tried? → A: bars, then runs of identical bars, then sections, all with every class; then sections with optional classes the role does not need dropped one at a time in this order: constraint_values, motif_notes, velocities, bar_registers, chords. The first attempt within the budget wins; if none fits, `orch.ctx.budget_too_small` with the smallest size reached.
- Q: What does each role need? → A: always locks, references, sections, tracks, key, meters, density, registers (track level), motifs (names, identities), constraints (ids), energy; plus chords for music_theorist, harmony_specialist, harmonic_analyst, bass_specialist, counterpoint_specialist, transition_specialist; velocities for rhythm_specialist, rhythmic_analyst, percussion_specialist, expression_specialist, mix_texture_reviewer; motif_notes for melody_specialist, counterpoint_specialist, form_specialist; constraint_values for lead_composer, form_specialist, genre_specialist, transition_specialist; bar_registers for orchestrator, mix_texture_reviewer. Role "" = general (base set only).
- Q: What do bar features contain? → A: per entry: bar (or from/to, or section label), chord symbols starting in it in score order (distinct in order of first appearance for sections), and per track with notes: n (note count by onset), lo/hi (pitch range), v (mean velocity, integer). Runs merge consecutive bars with identical chords and per-track (n, lo, hi, mean v).
- Q: How is the summary encoded and sized? → A: canonical compact JSON (sorted keys), schema "midigenesis.context" version 1; size = UTF-8 bytes of that text; estimated tokens = ceil(bytes / 4) (labelled estimate).
- Q: How are retrieved notes ordered and bounded? → A: by track score order, then start, pitch, id; maxNotes 1..1024 (default 256), truncation flagged; bars 1-based by note start; locked = note or track locked; ids not found are listed as missing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bounded summary of a long composition (Priority: P1)

When a role may consult a provider, it needs a compact description of the composition that fits the request budget.
The producer gets a deterministic symbolic summary of a composition of any length. The summary has these parts:

- **Section anchors**: label, type, start bar, length, energy, tension and lock state.
- **Tracks**: role, channel, program, engine, note count, register and lock state.
- **Motif library**: names, identities and, when needed, the exact motif notes.
- **Bar features**: chords, note counts, registers and velocities per track. They come at the most detailed level that
  fits the byte budget:
  - every bar;
  - runs of identical bars;
  - one entry per section.

The summary never exceeds its budget. If the identifiers it must keep cannot fit, it is refused with a reason; it is
never silently truncated.

**Why this priority**: The scope names "summarize long compositions" and the acceptance names "bounded context".

**Independent Test**: summaries are produced for a composition of about 20 minutes at several budgets. Each summary:

- is within its budget;
- uses a coarser level as the budget shrinks;
- is byte-identical when produced again.

A budget too small for the identifiers is refused.

**Acceptance Scenarios**:

1. **Given** a budget, **Then** the summary size is at most the budget.
2. **Given** a token budget, **Then** the byte budget is at most four bytes per token. This is a stated estimate, not a tokenizer.

---

### User Story 2 - No loss of lock and reference IDs (Priority: P1)

Every summary keeps every lock and every reference identifier, at every detail level:

- **Locks**: locked tracks, locked note ids, locked chord indices and locked sections.
- **References**: the content revision, section labels, track names, motif names and identities, and constraint ids.

A provider answer can therefore refer back to exact material, and nothing locked becomes invisible.

**Why this priority**: The acceptance names "no loss of lock/reference IDs".

**Independent Test**: a composition with many locked notes, a locked track, a locked chord and a locked section is
summarized for every role and budget that succeeds. Every identifier appears in the summary, and an independent
recount matches.

**Acceptance Scenarios**:

1. **Given** any successful summary, **Then** the lock lists equal the snapshot's lock summary exactly.

---

### User Story 3 - Role-preserving content and exact-note retrieval (Priority: P2)

Each role has documented information needs, and these are kept at every detail level:

| Role group | Needs |
|---|---|
| harmony roles | chords per bar or section |
| rhythm and expression roles | note counts and velocities |
| melody roles | exact motif notes |
| form and genre roles | section energy and constraint values |

Optional information the role does not need is dropped first. Exact notes are retrieved on demand, by track and bar
range or by note id. Retrieval is bounded and returns the snapshot revision the notes belong to.

**Why this priority**: The scope names "exact-note retrieval"; the lead asks that each role's needed information is preserved.

**Independent Test**: summaries are checked against oracles computed directly from the score:

- for a harmony role at section detail, the chord symbols of every section equal the oracle;
- for a rhythm role, the per-section note counts equal the oracle.

Retrieved notes equal an independent filter of the score, and requests over the limit are truncated and flagged.

**Acceptance Scenarios**:

1. **Given** a track and bar range, **Then** the retrieved notes equal the score's notes in that range, in a documented order.
2. **Given** unknown note ids, **Then** they are listed as missing; an unknown track gives `orch.ctx.bad_query`.

### Edge Cases

- **Empty score**: the summary has anchors and tracks, with no feature entries beyond empty bars.
- **Free-text constraint values**: values are cut to 120 bytes. A value that contains path-like or secret-like text is
  replaced by "[redacted]". The composition title is never included.
- **Focus window**: up to 64 bars are kept at bar detail in addition to the summary. A larger or invalid window gives
  `orch.ctx.bad_options`.
- **Out-of-range options**: a budget outside 1024..65536 bytes, a token budget under 256 or an unknown role id gives
  `orch.ctx.bad_options`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Summaries MUST be deterministic and MUST NOT exceed the byte budget (or four bytes per token when a token
  budget is set).
- **FR-002**: Summaries MUST include section anchors, track summaries, the motif library and bar features. The bar
  features use the most detailed level that fits.
- **FR-003**: Every lock id and reference id MUST be present in every successful summary. When they cannot fit, the
  summary is refused (`orch.ctx.budget_too_small`).
- **FR-004**: Each role's information needs MUST be kept. Only optional information the role does not need may be
  dropped, and every dropped class is listed.
- **FR-005**: Exact-note retrieval MUST return notes by track and bar range or by id. It returns at most 1024 notes,
  carries the revision, and flags truncation.
- **FR-006**: Summaries MUST pass the MG-179 / MG-203 minimization check: no title, no paths, no secrets.

### Key Entities

- **Context options**: role, byte budget, token budget, focus window.
- **Context summary**: the summary content, size, detail level, needs and omitted classes.
- **Note query and retrieval**: track, bars, ids and limit; notes, missing ids, revision and truncation.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of successful summaries fit the budget, across a composition of about 20 minutes and budgets from
  1 KB to 64 KB.
- **SC-002**: 100% of lock and reference ids are present in every successful summary.
- **SC-003**: Role-needed classes equal independent oracles at the coarsest detail level.
- **SC-004**: Retrieved notes equal an independent filter of the score in 100% of tested queries.

## Assumptions

- This is an autonomous run: decisions are documented reversible defaults, not owner approvals.
- Token counts are estimated at four bytes per token. The estimate is labelled as such, and actual usage comes from the
  provider (S071, S074).
- Non-goals: wiring the summary into every role's provider prompt (roles keep their own minimized briefs), and any
  learned summarization.
