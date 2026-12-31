# Feature Specification: Name what bound two near-identical variants (MG-1458, CAP-0137)

**Feature Branch**: `feat/spec-ahead-7`
**Created**: 2026-12-22
**Status**: Draft
**Input**: Ledger MG-1458 "candidate chooser, musician: present". AC-1: when two variants are nearly identical, the report names the constraint that bound them (lock, range or plan field); on the 10 fixture pairs of the variant fixture set it names the planted constraint in at least 9, and it gives no warning for an unconstrained pair (`core.variant.binding_constraint_named`). AC-2 persistence level label, AC-3 no-op reason in the inbox, AC-4 seed and scope shown and reproducible (studio window tests).

## Scope of this feature and its parts

This feature delivers AC-1 in the core first. The studio-window parts stay open in this feature (ruling 580; tasks T011 to T014). It is recorded only when all are met:

- **MG-1458 part B**: AC-2 `gui.candidate.persistence_level_label` (in memory / saved draft / approved on a branch).
- **MG-1458 part C**: AC-3 `gui.approval_inbox.noop_reason`; it reuses the diagnostics list of MG-1455 (a no-op result is a quarantined or summarized result with its reason).
- **MG-1458 part D**: AC-4 `gui.candidate.seed_scope_reproduces`; the core already makes a region regeneration repeatable by seed (variant i uses seed base + i); the split shows seed, track and bars and adds the reuse action.

- **MG-1458 part E**: the studio's variant panel shows the sentences of `VariantJobService::binding` for the selected job (test `gui.variant.binding_shown`).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a reversible lead default, not an owner approval.

- Q: What is "the variant fixture set"? → A: A table of 14 planted cases kept in this feature's test driver, each built from one small offline song: 10 constrained near-identical pairs (4 lock, 3 range, 3 plan field), 2 unconstrained near-identical pairs and 2 clearly different pairs.
- Q: What counts as "naming the planted constraint" when several are named? → A: The planted kind must be the first (strongest) one named; naming it second does not count.
- Q: Where does the note appear? → A: In the variant job's report text and its JSON view, per pair, computed when the report is read.

### Session 2026-12-31 (the take-over, checked against today's code)

- Q: When are two notes the same? → A: When track, pitch, start and length are the same, whatever their ids; a changed note counts
  once (FR-001). By id, the same music written in another order read as different.
- Q: One of several varied tracks is narrow or has a theme: does that bind the variants? → A: Only when the tracks so held have at
  least half of the scope's notes, as for locks (FR-002).
- Q: How are variants numbered in the sentence? → A: From 1, as the window lists them; the JSON keeps the index from 0.
- Q: Does a person see the sentence with this feature? → A: Not yet: no command or window reads variant jobs in words except the
  studio's variant panel. Showing it there is part E of this feature (task T011).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Learn why the alternatives all sound the same (Priority: P1)

A musician asks for several alternatives of a passage. Two (or more) come back almost the same. Instead of wondering whether the generator is broken, the musician sees a short note on the variant job: "variants 1 and 3 are nearly identical (5% of notes differ); bound by lock (14 of 16 notes in bars 5-8 are locked)", or "bound by range (Lead may use C4-E4 (4 semitones))", or "bound by plan field (Lead plays theme A in verse)". When the variants differ for no such reason, no note is shown.

**Why this priority**: it is the whole of this feature.

**Independent Test**: run the binding check on the 10 planted pairs and 2 unconstrained pairs of the variant fixture set; at least 9 of the 10 name the planted constraint kind, and the 2 unconstrained pairs give no note.

**Acceptance Scenarios**:

1. **Given** two stored variants of one job that are nearly identical and whose scope is mostly locked, **When** the job's report is built, **Then** it names "lock" with the locked share and the bars.
2. **Given** a near-identical pair whose varied track is limited to a narrow range by a song constraint or the plan's register, **When** the report is built, **Then** it names "range" with the allowed span.
3. **Given** a near-identical pair whose scope the plan fixes (a theme, anchors, or no variation for the section), **When** the report is built, **Then** it names "plan field" and which field.
4. **Given** a near-identical pair with none of these, **When** the report is built, **Then** it says "nearly identical; no lock, plan field or range explains it" as plain information, never a warning.
5. **Given** two variants that are not nearly identical, **When** the report is built, **Then** no note is given for that pair.
6. **Given** the planted fault that never names a constraint, **When** the test runs, **Then** fewer than 9 pairs are named and the test fails.

### Edge Cases

- Identical variants (same candidate) are nearly identical by definition; the same check applies.
- More than one constraint applies: all are named, strongest first (lock, then plan field, then range).
- Fewer than two stored variants: no note.
- A job whose stored records predate this feature: the note is computed from stored data only at report time; no record is rewritten.
- Mock-provider variants: labelled mock as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A pair of stored variants of one job MUST count as nearly identical when, inside the job's work scope, at most 10% of their notes differ (by pitch, start, length or presence) or when they are the same candidate.
- **FR-002**: For each nearly identical pair the report MUST name every binding constraint found: lock (share of the scope's notes that are locked is at least 50%), range (the varied track's allowed pitch span from a range constraint or the plan's register is at most 7 semitones), plan field (the plan gives the varied track a theme or anchors for the scoped section, or a variation of 0). A range or plan field counts only when the tracks and bars it holds have at least half of the scope's notes.
- **FR-003**: When none is found, the note MUST be plain information ("no lock, plan field or range explains it"), not a warning.
- **FR-004**: Nothing is stored or rewritten; the note is computed from stored candidates, the song, the plan and the constraints.
- **FR-005**: No provider is called; tests use the native engine and planted fixtures only.

### Key Entities

- **Near-identical pair**: two variant indices, the difference share, the scope.
- **Binding constraint**: kind (lock | plan field | range), detail text, bars.

## Success Criteria *(mandatory)*

- **SC-001**: On the 10 planted pairs, at least 9 name the planted kind.
- **SC-002**: On the 2 unconstrained near-identical pairs, 0 warnings and 0 named constraints.
- **SC-004**: The same music under other note ids is nearly identical; one narrow track of three equal ones binds nothing, two do (same test).
- **SC-003**: On 2 clearly different pairs, 0 notes.

## Assumptions

- The thresholds (10% difference, 50% locked, 7 semitones) are first defaults, recorded in the plan and changeable without a new id; they read no metric registry row and nothing the CHART reads.
- Effort for this feature about 2-3 hours; parts B to E come after it (above).
