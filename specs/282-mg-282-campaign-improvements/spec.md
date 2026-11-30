# Feature Specification: MG-282 Campaign improvements

**Feature Branch**: `worktree-agent-a1d3e992cc6fb61ad` (spec directory `282-mg-282-campaign-improvements`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-282 Campaign improvements: Add per-job resource budgets, checkpoint lineage, resumable agent stages and export of finalists. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Interrupted and resumed match deterministic baseline. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blocker.

- Q: What exactly must be identical between the interrupted and the uninterrupted run? → A: the lineage entries (sequence, job, stage, artifact path, artifact hash, entry hash), every stage record, every best MIDI file and the finalist manifest. Session counts and the campaign report's session fields may differ.
- Q: What is the "agent" stage that must be resumable? → A: the critique stage (offline metric critic producing a structured MG-281 critique) and the refine stage that acts on it. Both are checkpointed like the evolve and finalize stages; a provider-backed critic is out of scope for this feature.
- Q: How is the note cap applied? → A: after the evolve stage, on the best candidate's total note count; exceeding it fails the job (`job_over_budget`) before any further stage runs.
- Q: What happens to the wall-clock budget on resume? → A: it applies to the evolve stage of each job and is passed to evolution as its time budget; with a value > 0 determinism is not guaranteed and the documentation says so. It defaults to 0.
- Q: How are finalists ordered on equal scores, and are failed jobs eligible? → A: final composite score descending, then job id ascending; only completed jobs are eligible; the count is capped by the number of completed jobs.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Stop and resume a staged campaign without changing its result (Priority: P1)

A producer runs a long, unattended campaign of composition jobs. Each job now runs in stages: evolve candidates,
critique the best one (offline metric critic), refine it with critic-guided edits, and finalize it (score,
MIDI, result record). The campaign may be stopped at any point: after a set number of stages, by cancellation,
or by closing the application. Resuming continues at the next unfinished stage and ends with exactly the same
results as a run that was never interrupted.

**Why this priority**: The acceptance criterion is "interrupted and resumed match deterministic baseline".

**Independent Test**: run a 3-job campaign uninterrupted; run the same campaign stopping after 1 stage, then
resuming 3 stages at a time until complete; run it again cancelling after the 5th stage and resuming. All three
end with identical stage records, best MIDI hashes, lineage and finalist list.

**Acceptance Scenarios**:

1. **Given** a campaign stopped after any stage, **When** it is resumed, **Then** the next stage runs and the final results equal the uninterrupted baseline byte for byte.
2. **Given** cancellation during a stage, **Then** the partial stage is discarded and that stage reruns on resume.
3. **Given** a stage record or project file edited on disk after it was checkpointed, **Then** resume refuses with `campaign.artifact_mismatch`.

---

### User Story 2 - Checkpoint lineage (Priority: P1)

Every completed stage appends one lineage entry: sequence number, job, stage, artifact path, artifact hash and
the hash of the previous entry. The chain shows exactly how every finalist was produced and detects edits.

**Acceptance Scenarios**:

1. **Given** a finished campaign, **Then** the lineage has one entry per stage (4 per completed job, 1 failure entry per failed job), each chained to its predecessor.
2. **Given** a checkpoint edited without its integrity hash, **Then** `campaign.checkpoint_corrupt`; **given** a chain edited with a recomputed integrity hash, **Then** `campaign.lineage_broken`.

---

### User Story 3 - Per-job resource budgets (Priority: P2)

Each job can override population and generations, sets the number of critic-guided refinement proposals (0 =
skip refinement) and caps the size (note count) of its best piece. An optional wall-clock budget is allowed
but documented as machine-speed dependent (excluded from the determinism guarantee). A job that exceeds its
size cap fails with `job_over_budget`; the campaign continues with the other jobs.

**Acceptance Scenarios**:

1. **Given** a job with population 2 and 1 generation, **Then** its evolve record shows those values and at most 1 generation ran.
2. **Given** a job whose size cap is smaller than its result, **Then** it is recorded as failed (`job_over_budget`) and excluded from finalists; other jobs complete.
3. **Given** budget values outside their ranges, **Then** `campaign.config_invalid`.

---

### User Story 4 - Export finalists (Priority: P2)

When all jobs are finished, the best completed jobs (by final composite score, then job id) are exported to a
finalists folder with their MIDI files and a manifest naming rank, job, score, MIDI hash and the lineage entry
that produced each. The manifest says the ranking is a metric score, not musical quality. Export can also be
requested again later with a different count.

**Acceptance Scenarios**:

1. **Given** a finished campaign with 3 completed jobs and finalist count 2, **Then** 2 finalists are exported in score order with matching MIDI hashes.
2. **Given** no completed job, **Then** `campaign.no_finalists`; **given** a count outside 1..64, **Then** `campaign.bad_config`.

### Edge Cases

- A checkpoint from a different campaign configuration in the same folder: `campaign.config_mismatch`.
- A folder without a campaign: `campaign.no_campaign` on resume.
- Truncated checkpoint: `campaign.checkpoint_corrupt`.
- A job with refinement budget 0 or a critique without usable findings: the refine stage records "skipped" and keeps the evolved piece.
- The MG-129 campaign format and behaviour are unchanged; staged campaigns use their own schema names.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A staged campaign MUST hold a name, 1..256 jobs (unique directory-safe ids), shared evolution defaults and a finalist count (1..64); it MUST be serializable, validated and hashed.
- **FR-002**: Each job MUST run the stages evolve, critique, refine, finalize in order; each stage reads its inputs only from the previous stages' saved artifacts and writes its own artifact atomically.
- **FR-003**: Per-job budgets: population (0 = default, else 2..256), generations (0 = default, else 1..1000), refinement proposals (0..100 000), maximum notes (1..50 000 000), optional wall-clock seconds (>= 0, 0 = unlimited).
- **FR-004**: After every stage the checkpoint MUST be rewritten atomically with an integrity hash and a new lineage entry (seq, job, stage, artifact, artifact hash, parent hash, entry hash).
- **FR-005**: Resume MUST verify the checkpoint (integrity, chain) and the artifacts of the interrupted job before continuing at its next stage; stop conditions are a stage limit per session and cancellation (checked before every stage and inside long stages).
- **FR-006**: With no wall-clock budget, an interrupted-then-resumed campaign MUST produce identical lineage, stage artifacts, best MIDI files and finalist manifest to an uninterrupted run.
- **FR-007**: A job over its note cap or producing no candidate MUST be recorded as failed with a lineage entry and MUST not stop the campaign.
- **FR-008**: On completion the top finalists MUST be exported (MIDI copies + manifest with rank, job, score, MIDI hash, lineage sequence and a "not musical quality" note); export MUST also be callable on demand.
- **FR-009**: Errors: `campaign.config_invalid`, `campaign.config_mismatch`, `campaign.no_campaign`, `campaign.no_checkpoint`, `campaign.checkpoint_corrupt`, `campaign.lineage_broken`, `campaign.artifact_mismatch`, `campaign.bad_config`, `campaign.no_finalists`.
- **FR-010**: The critique stage uses only the offline metric critic; no provider call, no network, no GUI toolkit; MG-129 campaigns unchanged.

### Key Entities

- **StagedCampaign** (config), **StagedJob** with **JobBudget**, **Stage record**, **LineageEntry**, **Checkpoint**, **Finalist manifest**, **Report**.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of tested interruption patterns (stage limit 1 then 3 per session; cancellation after stage 5) end identical to the uninterrupted baseline.
- **SC-002**: Every lineage entry chains to its predecessor; 100% of the tampering cases tested are refused with their typed error.
- **SC-003**: Budget overrides are visible in stage records; over-budget jobs fail alone.
- **SC-004**: Finalist manifests list the requested number of best completed jobs with matching hashes.

## Non-Goals

- No claim that finalists are musically better; scores are composite metric scores.
- No provider-based agent stage in this feature (offline critic only); no parallel job execution.

## Assumptions

- Evolution (MG-091), critic-guided search (MG-281) and project files are deterministic per seed, and project files round-trip exactly.
