# Feature Specification: Concurrent role realisation from one MGL plan (MG-1276)

**Feature Branch**: `feat/mg-1237-1276-parallel-roles`

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-1276 Concurrent role realisation from one MGL plan. Experiment where several roles realise tracks from one MGL plan concurrently, scored per track and with the MG-745 merge check, against one role writing all tracks."

Ledger acceptance (verbatim):
- AC-1: An experiment arm has several roles realise tracks concurrently from one MGL plan, scored per track and with the MG-745 merge check, against an arm where one role writes all tracks. [pass: offline mock-provider run on a synthetic plan gives per-track scores and a merge-check result for both arms / fail: concurrent arm that skips the merge check]
- AC-2: Planned and checked offline on synthetic fixtures; no paid run without owner approval. [pass: offline dry plan / fail: arm that contacts a provider]

## Clarifications

### Session 2026-12-12

- Q: Which role realises each track in the concurrent arm? → A: Bass-named tracks `bass_specialist`, Lead/Melody-named tracks `melody_specialist`, percussion-channel tracks `rhythm_specialist`, every other track `orchestrator`; the single arm uses `lead_composer`. No concurrent role is a harmony role, because the plan fixes the chords (so the MG-1237 context check does not hold back tracks that only realise the plan).
- Q: What does a track score contain? → A: Notes count and chord-tone time share (MG-742 per-track chord fit, 0 when not scored); percussion tracks report notes only. FR-005.
- Q: What is the merge check compared against? → A: The common base (the compiled plan with empty tracks): findings of the arm's song absent from the base (MG-745 semanticFindings). FR-005.
- Q: Does a non-mock provider ever get used, even for a dry plan? → A: Never: both modes refuse it first with `orch.realise.not_offline` (AC-2); a paid arm needs a separate owner-approved protocol. FR-002.
- Q: Where does the experiment run from? → A: A Qt-free library function in the product core, exercised by CTest on a committed synthetic plan; no CLI command in this feature (offline arm only).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Compare concurrent roles with one role on the same plan (Priority: P1)

A researcher wants to know whether several roles writing tracks at the same time from one shared MGL plan give results
as coherent as one role writing every track. The experiment takes one MGL plan (sections, chords and the tracks to
write), runs two arms on it and reports, for each arm, a score per track and the result of the MG-745 semantic merge
check (register collisions, parallel fifths and octaves, chord-fit drops) on the combined song.

- Concurrent arm: one role per track, all started together through the MG-373 parallel batch from the same base
  (the plan compiled, with its tracks empty); results combined by the batch's single writer (with MG-1237 context
  checks), then the merge check runs on the combined song.
- Single arm: one role writes every track in one result; the merge check runs on that song too.

**Why this priority**: it is the experiment; without the merge check on the concurrent arm the comparison hides the
clashes parallel writing can create (AC-1 fail condition).

**Independent Test**: CTest `core.concurrent_realisation`, case `ac1`, on the synthetic plan
`tests/workspace/fixtures/concurrent_realisation_plan.mgl` with a mock provider.

**Acceptance Scenarios**:

1. **Given** the synthetic plan with tracks Bass, Pads and Lead and a mock provider answering each track request,
   **When** the experiment runs, **Then** the report has both arms; each arm lists a score per track (notes, chord-tone
   time share) for Bass, Pads and Lead, and a merge-check result (ran = true, finding count, finding keys).
2. **Given** a planted clash (the mock's Lead and Pads answers move in parallel fifths), **When** the experiment runs,
   **Then** the concurrent arm's merge check reports at least one `parallel_fifths` finding: proof the check runs on the
   concurrent arm rather than being skipped.
3. **Given** the same inputs twice, **When** run, **Then** the report digests are identical.

---

### User Story 2 - Offline only, with a dry plan (Priority: P1)

**Why this priority**: no paid run may happen without owner approval (AC-2).

**Independent Test**: `core.concurrent_realisation`, case `ac2`.

**Acceptance Scenarios**:

1. **Given** dry-plan mode, **When** the experiment is planned, **Then** it lists both arms (tracks, roles, number of
   provider calls each arm would make, the shared call budget) and the provider is called 0 times.
2. **Given** a provider that is not a mock, **When** the experiment is planned or run, **Then** it is refused with
   `orch.realise.not_offline` before any call (the counting provider records 0 sends).
3. **Given** an MGL plan with errors, **When** run, **Then** it is refused with `orch.realise.plan` and no call.

### Edge Cases

- A plan with no pitched tracks: refused with `orch.realise.no_tracks`.
- A role answer that is not a valid role result is quarantined; its track scores 0 notes, and the arm still reports
  its merge check.
- Percussion-channel tracks are realised but not scored for chord fit (MG-742 fit rules).
- Both arms share the same call budget limits (one call per track for the concurrent arm, one call for the single arm).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The experiment takes one MGL plan text, a provider and options (dry plan, workers); it compiles the plan
  and uses the compiled song with every track's notes removed as the common base of both arms.
- **FR-002**: Before any call it refuses a provider that is not a mock (`orch.realise.not_offline`), a plan that does
  not compile (`orch.realise.plan`) and a plan with no pitched track (`orch.realise.no_tracks`).
- **FR-003**: The concurrent arm runs one generation job per track (one role per track) in one MG-373 parallel batch
  from the base; each job sends one request naming its track and accepts a role result limited to that track.
- **FR-004**: The single arm runs one generation job with whole-song scope that sends one request naming every track.
- **FR-005**: For each arm the report lists per track: notes, chord-tone time share (MG-742 per-track chord fit) and
  the job outcome (concurrent arm: the outcome of that track's job; single arm: the outcome of the one job); plus the merge check (MG-745 semantic findings of the arm's song against the
  base): ran, count and keys; plus provider calls made.
- **FR-006**: Dry-plan mode returns both arms' planned jobs and call counts with no provider call.
- **FR-007**: The report has a stable JSON form and a digest over its deterministic content.

### Key Entities

- **Arm report**: arm name (`concurrent` | `single`), calls, per-track scores, merge-check result.
- **Experiment report**: plan hash, both arm reports, digest.

## Success Criteria *(mandatory)*

- **SC-001**: On the synthetic plan both arms report scores for all 3 tracks and a merge-check result.
- **SC-002**: The planted parallel-fifths clash is found in the concurrent arm (at least 1 finding).
- **SC-003**: Dry plan and non-mock refusal make 0 provider calls.
- **SC-004**: Two runs give the same digest.

## Assumptions

- This feature is the offline arm only; any paid run needs a separate owner-approved protocol and cap.
- Scores are descriptors and guards, not quality judgements (research rule).
- The base keeps the plan's sections, chords, key and track headers, so both arms realise the same plan.
