# Feature Specification: MG-216 Independent critic

**Feature Branch**: `worktree-agent-aa2f7586cc1d8077c` (spec directory `216-mg-216-independent-critic`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-216 Independent critic: Analyze actual score summaries/metrics and identify specific bar-level problems. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Structured actionable critiques, no claim of hearing audio. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker (symbolic, offline, deterministic; provider optional and exercised only with the scripted mock).

- Q: How is a finding produced and what do severity and confidence mean? → A: each chosen metric is localized (MG-272) to bar, track and phrase slices with the flag threshold (default 0.15 on the normalized scale); every flagged, known slice becomes a finding: value = slice value, typical = value - deviation (the median of its kind), severity = the flag confidence (slice confidence x min(1, |deviation| / (2 x threshold))), confidence = slice confidence; note ids are the slice's supporting notes (at most 32). Id = `<metric>@<kind><index>`; duplicates dropped; order severity desc, then metric order, then slice order; at most `maxFindings` (1..64, default 64), `truncated` set when cut.
- Q: When is a finding marked locked? → A: a track finding when its track is locked; a bar or phrase finding when every supporting note is locked or on a locked track, or when the region lies inside a locked section.
- Q: Which words count as a listening claim? → A: case-insensitive "heard", "hear ", "hearing", "listen", "sounds ", "sounded", "audible", "by ear", "to my ear", "i played it". Finding texts are generated from measurements only ("Bar 5: <metric> measures 0.20 against a typical 0.65 for bar slices (deviation -0.45, confidence 0.90)"); the basis line states "Symbolic score metrics only: no audio was rendered or listened to ..."; a provider commentary containing a listening claim falls back to offline with that reason.
- Q: What exactly may the critic read, and how is explicit context handled? → A: `CriticInput` = score of record, intent constraints and explicit context (at most 8 entries of at most 2000 bytes, else `orch.critic.bad_options`). `criticInputFrom(snapshot)` copies only the score and constraints. Explicit context is listed in `inputs` ("explicit context (n)") and `context`, included (truncated to 400 bytes per entry) in a provider brief, and never read by the offline findings.
- Q: How do findings map to roles and to the MG-281 critique? → A: metric category -> area (harmony, melody, rhythm, expression; arrangement and long-form -> arrangement) -> suggested role (harmony_specialist, melody_specialist, rhythm_specialist, expression_specialist, orchestrator). `toCritique` emits source offline, one finding per critic finding (id, area, track index or -1, 0-based start bar, bars, severity, metric, text), at most 64; it validates with the MG-281 strict parser.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Bar-level findings from the actual score (Priority: P1)

The producer asks the independent critic to review the current score. The critic measures the score with registered
symbolic metrics, locates the bars, tracks and phrases whose measurement deviates from the typical value of the piece,
and reports each as a structured finding:

- where: first bar and number of bars, and the track for track-level findings;
- what: the metric, the measured value, the typical value, the deviation;
- how sure: a severity and a confidence between 0 and 1;
- evidence: the supporting notes;
- what to do: an advisory suggestion and the specialist role whose area matches;
- whether the material is locked.

Findings are ordered by severity and bounded.

**Why this priority**: The acceptance is "structured actionable critiques" of "specific bar-level problems".

**Independent Test**: a hand-built eight-bar stepwise melody whose fifth bar leaps is flagged at bar 5 (and nowhere
else) for the stepwise measure, with a lower value than the typical one, its four notes as evidence, and the melody
specialist as the suggested role.

**Acceptance Scenarios**:

1. **Given** the same score and options, **Then** the critique is identical.
2. **Given** a score with no notes, **Then** the critic reports `orch.critic.empty_score`.
3. **Given** an unregistered or duplicated metric, a threshold outside (0, 1] or a finding bound outside 1..64, **Then** the critic reports `orch.critic.bad_options`.

---

### User Story 2 - Honest critique: no claim of hearing (Priority: P1)

The critique states what it rests on: symbolic score metrics only, no audio rendered or listened to, no taste
judgement. No finding, suggestion or summary claims to have heard the music. Metrics that cannot be computed on the
score are listed as unknowns with the reason, never scored as problems. When nothing deviates, the summary says that
this does not show the piece is free of problems. A provider commentary that claims listening is rejected and the
critique falls back to offline.

**Why this priority**: The acceptance names "no claim of hearing audio".

**Independent Test**: every finding text, suggestion and summary passes a listening-claim detector; a harmony metric on
a score without chords is listed as unknown; a mock commentary "I listened to it ..." is rejected.

---

### User Story 3 - Independence from the proposing roles (Priority: P1)

The critic reads only the score of record and the intent constraints. It never sees proposal rationales, pending
changes, revision history or another role's output unless the caller passes context explicitly; such context is
recorded in the report, offered to an enabled provider, and never changes the offline findings.

**Why this priority**: an independent critic must not grade its colleagues by their own explanations.

**Independent Test**: after approving a change whose rationale contains a distinctive marker, the critique of the new
snapshot equals the critique of the same score in a fresh snapshot and does not contain the marker; adding explicit
context leaves every finding unchanged and is listed among the inputs.

---

### User Story 4 - Interoperable critique (Priority: P2)

The findings convert to the existing structured critique format (MG-281 `midigenesis.critique` v1), which validates and
maps to localized operators, so later roles (revision specialist, critic-guided search) can act on them.

### User Story 5 - Optional provider commentary (Priority: P3)

As for the other roles: optional, bounded and minimized, mock-labelled, with offline fallback.

### Edge Cases

- Locked material: findings on locked tracks or regions holding only locked notes are marked locked (nothing can be
  revised there).
- A metric that cannot be localized (unsupported family) is listed as unknown with the reason.
- Explicit context beyond 8 entries or 2000 bytes each is refused (`orch.critic.bad_options`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The critic MUST report findings localized to bars (with track or phrase where applicable), each with metric, value, typical value, deviation, severity, confidence, supporting notes, lock flag, suggested role, text and suggestion.
- **FR-002**: Findings MUST be ordered by severity and bounded (at most 64), deterministic for the same input.
- **FR-003**: Unknown metrics MUST be reported with a reason and never produce findings.
- **FR-004**: No output text MAY claim to have heard or listened to audio; the report MUST state its symbolic basis; provider commentary claiming listening MUST be rejected.
- **FR-005**: The critic's input MUST be limited to the score, the intent constraints and explicitly passed context; explicit context MUST NOT change the offline findings.
- **FR-006**: Findings MUST convert to a valid MG-281 critique.
- **FR-007**: The critic MUST propose no change; provider use MUST follow the MG-203 policy.

### Key Entities

- **Critic input**: score, intent constraints, explicit context.
- **Critic finding**: id, area, metric, kind, bar, bars, track, value, typical, deviation, severity, confidence, note ids, locked, suggested role, text, suggestion.
- **Critic report**: findings, unknowns, metrics, inputs, context, basis, summary, commentary, provenance, truncated, error.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The hand-built leap bar is flagged at bar 5 and only there; its value is below the typical value, as an independent recount confirms.
- **SC-002**: 100% of findings in the tests carry every structured field, a registered suggested role and a non-empty suggestion.
- **SC-003**: 0 outputs claim listening; 100% of uncomputable metrics appear as unknowns.
- **SC-004**: Critiques before and after an approved change with a distinctive rationale are identical for the same score; existing Debug, Release and core-only suites keep passing.

## Assumptions

- The measures are the registered metric families and their MG-272 localization; the families carry their own register
  sources (S001, S002, S003, S004, S006, S007, S009, S010, S018, S020, S023, S035, S036, as mapped for MG-216). No new
  measure is introduced.
- Default metrics are the MG-281 offline critic metrics (stepwise motion, leap recovery, gap fill, dissonance rate,
  chord-tone ratio, accent alignment); callers may choose any registered metrics.
- Non-goals: audio rendering or analysis, quality scores, proposing changes (MG-217), reading role rationales.
