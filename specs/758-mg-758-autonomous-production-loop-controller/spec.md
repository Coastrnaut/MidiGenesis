# Feature Specification: Autonomous production loop controller

**Feature Branch**: `feat/mg-758-764-auto-loop`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-758 (R6-091). Autonomous production loop controller. Why: theme T18 (Autonomous song production loop with guards); informs paper reasons C06-R2, C06-R4, C02-R4, C04-R3 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: autonomous mode becomes a bounded check-repair-select loop whose check is the brief constraint set (not the song's own median, C06-R4), whose accepted state is guarded by a full re-check (C06-R2), and which never touches accepted main. Basis: Madaan et al. 2023, doi:10.48550/arXiv.2303.17651 (iterative refinement with feedback); Huang et al. 2023, doi:10.48550/arXiv.2310.01798 (self-correction without external feedback does not help, so the loop's check is an external deterministic one). Acceptance: on each authored mock script the loop ends in the documented state with the documented step sequence; no accepted-main revision changes during a run (main revision hash equal before and after); a repair that breaks a satisfied constraint is refused by the re-check and logged; two runs with the same seed give byte-identical draft revisions and decision logs. Failure that must be detectable: a run changes accepted main, stages a revision that fails a previously satisfied constraint, or two same-seed runs differ."

**Ledger scope**: A check-driven loop on top of autonomous mode (MG-369): plan -> realise -> check (R6-007 adherence fields, R6-012 recurrence ceiling, R6-014 seam diagnostics) -> locate -> repair (R6-037 located repair; resample only in the resample ablation) -> select -> stop, with replaceable locator, selector and stop policy (defaults: first failed check in lexicographic order, greedy best, fixed 8 iterations). Draft branch only, admission before any provider request, re-check before staging, locks and exclusions honoured, never promotes. Authored mock scripts under tests/r6/autonomy/scripts/. Tests: `core.r6_auto_loop`, `core.r6_auto_loop_draft_only`, `core.r6_auto_loop_recheck`, `core.r6_auto_loop_mock_scripts`.

## Clarifications

### Session 2026-12-06

- Q: Which check drives the loop? → A: The R6-007 brief fields (tempo, metre, realised key, length, sections, chord fit) as hard constraints, then R6-012 and R6-014 diagnostics as guards; the MG-216 typicality findings are reported, not optimised (FR-003).
- Q: Repair source? → A: R6-037 located repair for the located fault; the deterministic revision specialist's mechanism (the track's planned engine re-run over the located window with a new seed) for engine faults; plan faults are reported, not repaired by a model (no provider call in Round 6) (FR-004, FR-005).
- Q: Where do results go? → A: Draft branch of the autonomous session only, staged with checkpoints by the existing MG-368 rules; main changes only by the person's explicit promotion (FR-009).
- Q: Provider calls? → A: None: plans come from frozen MGL files (R6-004 songs or recorded LLM plans), the deterministic mock provider (R6-032, label mock) is a test fixture only, 0 USD, zero outbound connections; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension (not part of pass; needs a new owner cap) (FR-002, FR-012).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-012).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A bounded loop improves a draft against the brief (Priority: P1)

A person (or an agent or experiment runner acting through the CLI and MCP tools) has started an autonomous session on a draft branch with explicit limits. They hand the loop a frozen song plan (a fixed MGL file: one of the frozen R6-004 songs or a recorded plan) and the brief's constraints. The loop realises the plan with the offline engines, checks the song against the brief constraints, locates the first failed constraint it can repair, repairs only that place, selects the better song, stages it on the draft and repeats until no constraint fails or the iteration limit is reached. The result is a draft revision the person can inspect and later promote themselves, plus an ordered step record of what the loop did and why.

**Why this priority**: this is the loop itself; every later feature of the phase (stop rules, decision log, fault taxonomy, diverse selection, the studio `auto` commands, E29) builds on it.

**Independent Test**: Run the loop on a frozen song with a located constraint that the first realisation fails; check that the draft ends on a song that satisfies it (or the limit is reached), that the step sequence is plan, realise, check, locate, repair, check, select, stage, ..., stop, and that every iteration's checks are recorded.

**Acceptance Scenarios**:

1. **Given** a started autonomous session on a draft branch and a frozen plan whose first realisation fails one repairable constraint, **When** the loop runs with the default policies, **Then** it locates that constraint, repairs only the located track and bars, stages each selected improvement on the draft and ends with outcome `satisfied` or `max_iterations`, and the step record lists every step in order.
2. **Given** a frozen plan whose first realisation satisfies every constraint, **When** the loop runs, **Then** it stages that realisation on the draft once and ends with outcome `satisfied` after iteration 0 without any repair step.
3. **Given** a frozen plan that fails only a plan-level constraint (tempo, metre, length or section layout), **When** the loop runs, **Then** it reports the failed constraint, makes no repair and ends with outcome `plan_faults_only`.
4. **Given** the iteration limit, **When** the limit is reached with a constraint still failing, **Then** the loop stops with outcome `max_iterations` and the draft holds the best selected song.
5. **Given** a session that is not autonomous, not started by the person, or whose branch is not a draft, **When** the loop is asked to run, **Then** it is refused with a typed error and nothing is written.

---

### User Story 2 - Accepted main never changes (Priority: P1)

The person relies on the rule that autonomous work stays on the draft: the accepted main branch changes only when they promote the draft themselves.

**Why this priority**: changing main during a run is the first detectable failure named for this feature.

**Independent Test**: Record the main branch's head revision before a run, run the loop on every authored script, compare the head after.

**Acceptance Scenarios**:

1. **Given** any run (every authored script and every frozen-song run of the tests), **When** it ends in any outcome, **Then** the main branch head revision is identical before and after and every write of the run went to the session's draft branch.
2. **Given** the loop's own code path, **When** a run ends, **Then** no promotion was made (the session has no promotion decision from the run).

---

### User Story 3 - The re-check guards every staged revision (Priority: P1)

Every brief constraint that the current draft satisfies must still be satisfied by any revision the loop stages; a repair that fixes one place but breaks a satisfied constraint is refused and recorded, and the draft keeps its previous revision.

**Why this priority**: staging a revision that fails a previously satisfied constraint is the second detectable failure named for this feature (paper reason C06-R2).

**Independent Test**: A mock script whose repair changes the tempo of a song whose tempo was satisfied; the run records the refusal and the draft is unchanged by that repair.

**Acceptance Scenarios**:

1. **Given** a draft that satisfies the brief tempo, **When** a repair candidate changes the tempo, **Then** the candidate is refused by the re-check with code `orch.recheck.broken`, the refusal is recorded in the step record, and the draft head is unchanged.
2. **Given** a repair candidate that keeps every satisfied constraint but satisfies fewer constraints overall than the current best (a regressing repair), **When** selection runs, **Then** the candidate is not selected (greedy best keeps the current song), the reason is recorded, and nothing is staged for it.
3. **Given** a candidate whose recurrence rises over the declared ceiling, **When** it is checked, **Then** it is refused by the recurrence guard and recorded.

---

### User Story 4 - Authored mock scripts end in their documented states (Priority: P2)

A maintainer runs the five authored mock scripts (good plan, provider refusal, malformed MGL, repair that breaks a satisfied constraint, regressing repair) through the loop with the deterministic mock provider; each script documents its expected outcome and step sequence, and the run must match it exactly. Every mock request is admitted by the autonomous session first.

**Why this priority**: the scripts pin the loop's behaviour on the process faults it must survive.

**Independent Test**: Run every script under tests/r6/autonomy/scripts/ and compare outcome and step sequence with the script's `expect` block.

**Acceptance Scenarios**:

1. **Given** the good-plan script, **When** it runs, **Then** the outcome is `satisfied` and the steps are exactly the documented ones.
2. **Given** the refusal script (the mock provider refuses the plan request), **When** it runs, **Then** the outcome is `plan_refused`, nothing is staged and the draft head is unchanged.
3. **Given** the malformed-MGL script, **When** it runs, **Then** the outcome is `plan_malformed` with the first diagnostic code recorded, and nothing is staged.
4. **Given** the breaking-repair script (iteration limit 2, every repair changes the satisfied tempo), **When** it runs, **Then** each repair is refused by the re-check and recorded, the draft keeps the iteration-0 revision and the outcome is `max_iterations`.
5. **Given** the regressing-repair script (iteration limit 2, every repair satisfies fewer hard checks), **When** it runs, **Then** each regressing candidate is not selected and recorded, the draft keeps the iteration-0 revision and the outcome is `max_iterations`.
6. **Given** an autonomous session whose request limit is smaller than the script's requests, **When** the script runs, **Then** the request over the limit is not sent to the mock provider, the run ends with outcome `not_admitted` and the admission refusal code is recorded.

---

### User Story 5 - Same seed, same run (Priority: P2)

An experiment runner repeats a run with the same plan, brief, options and seed and must get byte-identical draft revisions and an identical step record.

**Why this priority**: two different same-seed runs is the third detectable failure named for this feature.

**Independent Test**: Run each script and one frozen-song run twice in fresh workspaces with the same seed; compare the staged song revision hashes and the serialized step records byte for byte.

**Acceptance Scenarios**:

1. **Given** two fresh workspaces and the same inputs and seed, **When** the loop runs in each, **Then** the sequence of staged song revision hashes and the serialized step records are byte-identical.
2. **Given** a different seed, **When** a repair runs, **Then** the record names the seeds used, so the difference is attributable.

### Edge Cases

- The located track is locked, lies in a locked section or has locked notes in the located bars on the draft: the repair is refused (`lock`), recorded, and the loop locates no other fault in that iteration; the iteration counts.
- The located track is in the run's excluded tracks: the repair is refused (`excluded`) and recorded the same way.
- A repair transaction is refused by the engine (the track does not play in the located bars): recorded as `repair_refused` with the transaction's code; the draft is unchanged.
- A brief that states no field and no located constraint: the loop has nothing to check; the realisation is staged and the outcome is `satisfied` (no constraint fails), recorded as such.
- The mock provider refuses or fails a repair request: no automatic resend; the run ends with outcome `no_candidate` and the failure code is recorded.
- The plan compiles but its first realisation is refused by the recurrence guard: it is still staged as the starting point (there is no earlier revision to keep) and the guard finding is recorded; later candidates must not be flagged.
- A session paused or closed during a run: the next admission fails and the run ends with `not_admitted`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The loop MUST run only for an autonomous session that the person has started, whose branch is a draft branch; otherwise it MUST refuse with a typed error (`orch.auto.mode`, `orch.auto.not_started`, `orch.auto.loop.not_draft`) before writing anything; before every iteration the loop re-reads the session, and a session that is no longer active ends the run with outcome `not_admitted`.
- **FR-002**: The loop MUST take its plan from a frozen MGL plan text (an R6-004 song or a recorded plan) or from the deterministic mock provider's script; it MUST NOT call any other provider (the mock provider is a test fixture only; paid or live-local arms are out of scope), and every mock request MUST be admitted by the autonomous session (request, time and cost limits, the run's earlier mock requests counted) before it is sent, and recorded in the step record as a 0-cost `mock` request.
- **FR-003**: Each evaluation MUST check the realised song against the brief constraints: the brief fields tempo, metre, realised key (notes only), length, sections and chord fit per track, plus any located constraints of the brief (track, bars, pitch bound or note count); check ids are `brief.<field>`, `chord_fit.<track>` and `located.<nn>` (two-digit index in brief order); the recurrence ceiling (R6-012) and the seam diagnostics (R6-014) MUST be recorded as guards (the seam metrics are never optimised, FR-013); the song's own typicality findings MUST NOT be optimised.
- **FR-004**: The default locator MUST pick the first failed repairable check in lexicographic order of check id; tempo, metre, key, length and sections are plan faults (reported, never repaired; the realised key is not attributable to one track); chord fit and located constraints are repairable.
- **FR-005**: The default repair MUST be the located repair (re-realise only the located track and bars with the track's planned engine and a new seed; the same mechanism serves engine faults such as chord fit); the resample arm (whole song with a new seed) MUST be selectable as an option; in a mock script with repair responses, the repair MUST be the mock provider's revised plan.
- **FR-006**: Before any candidate is staged, every brief field the current draft song satisfies MUST be re-checked on the candidate (R6-017 gate), and every other hard check (chord fit, located constraints) the current song satisfies MUST hold on the candidate too (full re-check); a candidate that breaks one MUST be refused, recorded with `orch.recheck.broken` listing the broken checks, and not staged.
- **FR-007**: A candidate whose recurrence exceeds the declared ceiling, or that touches a locked track, section or note or an excluded track, MUST be refused and recorded.
- **FR-008**: The default selector MUST keep the current best unless the candidate is better on the lexicographic objective (more satisfied hard checks, then a smaller total distance of the failed hard checks; equal keeps the current best); the default stop policy MUST stop after 8 repair iterations; locator, selector and stop policy MUST be replaceable by later features without changing the loop.
- **FR-009**: Each selected song MUST be staged on the session's draft branch with a stage checkpoint; the main branch MUST NOT be written and the loop MUST NOT promote.
- **FR-010**: The run MUST end in exactly one documented outcome: `satisfied`, `plan_faults_only`, `max_iterations`, `plan_refused`, `plan_malformed`, `no_candidate`, `not_admitted`; the outcome is a result field, not an error, and this feature defines no exit code (the studio CLI of MG-767 maps outcomes to its R6-061 classes).
- **FR-011**: The run MUST produce an ordered step record (step kind: `plan`, `realise`, `check`, `stage`, `locate`, `repair`, `recheck`, `select`, `stop`; iteration, input and output song revision, checks, located fault, action and seed, refusal or selection reason) that is deterministic: same inputs and seed give byte-identical records and staged revisions.
- **FR-013**: The seam metrics (MG-756, R6-014: cadence at boundary, closing tonic, closing long note, pitch jump, density step, harmonic continuity; ids `seam.*`) are E29 held-out guards and MUST NOT be optimised: they are recorded in each evaluation only, no check, objective, selector or stop rule reads them, and a located constraint naming one MUST be refused with `orch.auto.loop.options`. The loop calls the seam metrics only through their public report API. Reversible lead decision 2026-12-06 (red-team M3 on MG-756): a never-optimised guard set rather than a separate declared seam objective; a later feature that wants a seam objective needs its own declared, non-E29 metric set and an E29 deviation. For an MG-760 arm, closing tonic and closing long note hold by construction (red-team M2); the loop never scores them, so they are never evidence of loop quality.
- **FR-014**: The loop MUST declare its objective metric set (`brief.tempo`, `brief.metre`, `brief.key`, `brief.length`, `brief.sections`, `chord_fit.*`, `located.*`) and the E29 held-out guard set (the six seam metric ids from the seam metric API and the R6-012 recurrence ceiling); the two sets MUST share no `seam.*` id. CTest `core.r6_auto_objective_guard` checks the clean sets pass, that a planted seam id (exact, bare name or `seam.*` pattern) in the objective fails with `orch.auto.objective_guard_overlap`, that every check id of real evaluations is in the declared objective set, and that the registered E29 text still names the seam metrics as held-out guards not in the objective (red-team M3 on MG-756, corrected from E26 to E29).
- **FR-012**: The loop MUST be offline (zero outbound connections, 0 USD), part of the Qt-free core, and its records MUST hold no credentials, raw transcripts or user paths; mock and offline-engine results are labelled `mock` or `offline` and never counted as model results.

### Key Entities

- **Loop options**: plan source, brief constraints, seed, arm (located repair or resample), iteration limit, recurrence ceiling, excluded tracks.
- **Check result**: check id, family (hard or guard), satisfied, distance, repairable.
- **Evaluation**: the checks of one song, its revision, satisfied-hard count.
- **Located fault**: check id, track, bar range, repair target.
- **Step**: kind, iteration, revisions in and out, evaluation, fault, action, seed, reason.
- **Loop run**: outcome, iterations, steps, staged revisions, main revision before and after.
- **Mock script**: ordered provider responses (plan, refusal, malformed text, repair) plus the expected outcome and step sequence.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 5 of 5 authored mock scripts end in their documented outcome with exactly their documented step sequence.
- **SC-002**: In 100% of test runs the main branch head revision is identical before and after the run.
- **SC-003**: 100% of staged revisions keep every brief field the previous draft satisfied; the planted breaking repair is refused in 1 of 1 runs and recorded.
- **SC-004**: Two same-seed runs of every script and of the frozen-song run give byte-identical staged revisions and step records (100%).
- **SC-005**: On a frozen song with a failed located constraint and the default limit, the loop reaches `satisfied` or stops at exactly 8 repair iterations, never more.

## Assumptions

- The brief constraints come from a brief targets sidecar (R6-004 `midigenesis.r6.brief_targets.v1`) or, when none is given, the plan's own declarations; located constraints use the MG-682 kinds (`max_pitch`, `min_pitch`, `note_count`).
- Staging is a draft-branch revision plus a stage checkpoint; loop candidates are not role-task results, so the MG-363 candidate-record path is not used (reversible lead decision).
- One iteration = locate, repair, check, select, stage-or-keep; iteration 0 is the initial plan realisation.
- Seam diagnostics are recorded per evaluation as descriptors; they do not gate (they have no frozen thresholds).
- The step record here is an in-memory ordered list serialized to JSON; the durable, hash-chained decision log is MG-762.
