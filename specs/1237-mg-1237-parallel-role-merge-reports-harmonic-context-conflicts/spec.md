# Feature Specification: Parallel role merge reports harmonic-context conflicts (MG-1237)

**Feature Branch**: `feat/mg-1237-1276-parallel-roles`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1237 Parallel role merge reports harmonic-context conflicts. When parallel role results are merged (MG-373), a result whose harmonic context (chord bars, key, form) changed since its base because an earlier merged result in the same batch changed it is reported as a context-stale conflict naming the changed bars."

Ledger acceptance (verbatim):
- AC-1: Two parallel tasks: one rewrites chords in bars 5-8, the other writes a melody for bars 5-8 against the old chords: the run report lists a context-stale conflict naming bars 5-8. [pass: planted two-task run with a mock provider / fail: footprint-only merge (today)]
- AC-2: Two parallel tasks on disjoint bars and unrelated harmony merge with no conflict. [pass: planted disjoint run / fail: flagging every pair]

## Clarifications

### Session 2026-12-12

- Q: Which side of a harmony/melody pair is reported when both are in one batch? → A: The later one in plan order (the merge order); the earlier merged one stays merged. Recorded in US1 scenario 2 and FR-003.
- Q: Should a stale result be dropped, merged with a warning, or kept as its own candidate? → A: Kept as its own candidate and not merged (the MG-373 conflict rule; nothing is lost). FR-004.
- Q: Which roles change harmonic context by default? → A: `harmony_specialist` and `form_specialist`; any job may override with an explicit declaration (yes or no). FR-001.
- Q: Does unpitched percussion depend on harmony? → A: No: a dependent side touching only percussion-channel tracks is never stale. FR-003, US2 scenario 2.
- Q: Is the check on by default for every caller, including the full-song workflow? → A: Yes, on by default; a per-batch switch exists for the planted failure; the full-song workflow's foundation stage has harmony and lead windows on the same bars, so it runs them in two batches (harmony first). FR-007, Assumptions. (Corrected in review 2026-12-12: the first answer wrongly said its stages run one role on disjoint bars.)

### Session 2026-12-23

Answers are the independent reader's repair sentences (reader ae11, 2026-12-23).

- Q: What are the context bars of a conflict? → A: The sorted 1-based bars that both results touch (the shared part of their FR-002 bars).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A melody written against old chords is not merged silently (Priority: P1)

A person runs several assistant roles at once (MG-373 parallel batch). The harmony role rewrites the chords of bars 5-8
while the melody role writes a melody for the same bars, reading the old chords. Today both results touch different
tracks, so the batch merges both and the melody now sounds against chords it never saw. With this feature the batch
report lists the melody result as a context-stale conflict that names bars 5-8 and the role whose change made it stale;
the melody is kept as its own candidate for the person to review, never merged into the draft.

**Why this priority**: it is the whole feature; without it the merged draft can hold parts written against different
harmony with no warning.

**Independent Test**: planted two-task batch with a mock provider (CTest `core.parallel_role_context_stale`, case `ac1`).

**Acceptance Scenarios**:

1. **Given** a song with a Chords track and a Lead track and a batch of two independent tasks (harmony role adds or
   changes Chords notes in bars 5-8, melody role adds Lead notes in bars 5-8), **When** the batch runs, **Then** the
   report lists the melody job with outcome `conflict`, conflict kind `context_stale`, context bars 5, 6, 7, 8 and
   `conflict_with` naming the harmony job; the harmony job is merged; the melody result is stored as its own candidate.
2. **Given** the same batch in the opposite plan order (melody first, harmony second), **When** it runs, **Then** the
   harmony job is the one reported as `context_stale` on bars 5-8 (the later result in plan order is held back),
   so no merged draft holds both.
3. **Given** the planted failure (the context check switched off, i.e. today's footprint-only rule), **When** the same
   batch runs, **Then** both jobs merge; the test asserts this to prove the check is what catches AC-1.

---

### User Story 2 - Unrelated work still merges (Priority: P1)

Roles working on bars or tracks that do not share harmonic context keep merging together as before.

**Why this priority**: flagging every pair would make parallel roles useless (AC-2 fail condition).

**Independent Test**: planted disjoint batch (`core.parallel_role_context_stale`, case `ac2`) plus the unchanged
MG-373 check `core.parallel_roles_standalone`.

**Acceptance Scenarios**:

1. **Given** a harmony job on bars 1-4 and a melody job on bars 5-8, **When** the batch runs, **Then** both merge and
   no job has a conflict.
2. **Given** a harmony job on bars 5-8 and a drums (percussion-channel) job on bars 5-8, **When** the batch runs,
   **Then** both merge: unpitched percussion does not depend on the harmony.
3. **Given** two non-harmony jobs (bass and melody) on the same bars and different tracks, **When** the batch runs,
   **Then** both merge (footprint rule unchanged).

### Edge Cases

- Both jobs are harmony jobs on overlapping bars of different tracks: the later one is context-stale (each changes the
  other's harmonic context).
- A result whose footprint overlaps an earlier merged result is still reported as an ordinary overlap conflict
  (`overlap`, MG-373 cells); the overlap rule is checked first.
- Analysis jobs (findings only), quarantined and failed jobs never cause or receive a context-stale conflict.
- A harmony result that was itself not merged (conflict, quarantined) does not make later results stale.
- A whole-song footprint already overlaps everything (MG-373) and is reported as `overlap`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A generation job "changes harmonic context" when its role is `harmony_specialist` or `form_specialist`,
  or when the job declares it explicitly; a job may also declare that it does not.
- **FR-002**: The context bars of a merged result are the bars its footprint touches (note cells and chord bars).
- **FR-003**: During the single-writer merge (plan order), a generation result that passes the overlap rule is a
  context-stale conflict when an earlier merged result shares at least one context bar with it and either of the two
  changes harmonic context, unless the dependent side touches only percussion-channel tracks.
- **FR-004**: A context-stale result gets outcome `conflict`, conflict kind `context_stale`, the sorted shared bars
  (1-based) and the key of the earlier merged result; it is stored as its own candidate and not merged.
- **FR-005**: Every conflict carries a conflict kind: `overlap` (footprint cells), `context_stale` (FR-003) or
  `merged_draft` (not applicable on the combined draft).
- **FR-006**: The batch report digest covers the conflict kind and context bars only when a context-stale conflict is
  present, so digests of batches without one are unchanged.
- **FR-007**: The check can be switched off per batch (used only by the planted-failure case and by callers that want
  the MG-373 footprint-only rule); it is on by default.
- **FR-008**: Nothing new is sent to any provider; the check reads only results already computed (mock providers in
  tests, no network).

### Key Entities

- **Job report**: per job key, outcome, conflict kind, context bars, conflicting job key.
- **Context bars of a conflict**: the sorted 1-based bars that both results touch (the shared part of their FR-002 bars).

## Success Criteria *(mandatory)*

- **SC-001**: In the planted AC-1 batch the report names bars 5-8 as context-stale in 100% of runs over 1, 2 and 8
  workers (10 runs each), with identical digests.
- **SC-002**: In the planted AC-2 batches 0 conflicts are reported.
- **SC-003**: The existing MG-373 parallel check keeps passing unchanged.
- **SC-004**: The planted failure (check off) merges both AC-1 jobs, proving the test detects the old behaviour.

## Assumptions

- Role results are note patches (MG-362), so a harmony change in a parallel batch is a change to notes of a
  harmony-bearing part made by a harmony or form role; key and form changes made outside role results (plan edits)
  are not part of a parallel batch and already conflict through plan paths or whole-song footprints.
- Percussion means a track on the GM percussion channel (channel 10).
- Without tools the full-song workflow (MG-375) composes the same song as before. With tools a lead window now sees
  the harmony of its own bars (before, it saw those bars empty), so a tool-using model may write a different lead.
  The saved draft's number also changes, because a song now takes eight merges instead of six.
  The workflow's foundation stage has harmony and lead windows on the same bars; in one batch every such lead window would be held back as stale. The stage therefore merges the
  harmony windows first and then runs the lead windows on that draft, with the check on. Its other stages hold no
  harmony or form role. `core.full_song_standalone` checks that every part, the lead included, is complete.
