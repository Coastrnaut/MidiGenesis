# Feature Specification: Lab arm declared-key check

**Feature Branch**: `feat/mg-887-893-amend1206b` (group branch, slot 2)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-889 (engineering amendment followups1206b). Research finding (research/paper e6c3372c2,
docs/lab/paper/v2/deviation-log.md, E57 row): for P001 ("D minor", seed 2026) `studio lab arm` arms A1 and A2 realise
D major although the constraint set says D minor in every arm (a realisation miss of class "mode", not a parse miss).
Possible causes: (a) refinement changes the mode; (b) the notes-only estimator confuses parallel major and minor.
Dependencies MG-720, MG-736, MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Which hints does the P001 test pass to the arms? → A: The tuning prompt's own hints (genre `ambient`, tempo 66,
  docs/lab/engineering/protocol/prompts/tuning.json) with prompt id P001, as the MG-286 cells and E57 run them
  (autonomous default: the run the finding came from).
- Q: Does `mode_agrees` compare the declared key with the stored key or with the estimate? → A: With the notes-only
  estimate (the evidence adherence scores); the stored key is reported beside it so a stored-key change is visible
  too. Tonic agreement is reported separately as `tonic_agrees` (same null rule).
- Q: Where is the trace recorded and how is the follow-up named? → A: In the feature folder (trace.md) with the three
  reports' numbers; the follow-up is a proposed id for the lead's next amendment window, named in trace.md and in the
  agent's report (this feature never allocates ids).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See the declared and the realised key of an arm (Priority: P1)

A researcher runs `studio lab arm` for a prompt and seed with the key report option and reads, next to the arm's usual
result, the key the constraint set declares, the key stored in the realised song, the notes-only key estimate of the
realised notes (the MG-736 key module, the same evidence `studio adherence` uses) and the realised pitch-class
histogram.

**Why this priority**: without it a mode miss cannot be told apart between a realisation that changes the mode and an
estimator that misreads the notes.

**Independent Test**: `cli.r6_lab_arm_key_report`.

**Acceptance Scenarios**:

1. **Given** P001 (its text and hints from docs/lab/engineering/protocol/prompts/tuning.json) and seed 2026, **When**
   `studio lab arm --arm A0|A1|A2 --key-report` runs, **Then** each result has a `key_report` naming the declared key
   D minor, the stored key, the notes-only estimate and a 12-bin pitch-class histogram whose shares sum to 1.
2. **Given** the same command run twice, **When** the outputs are compared, **Then** they are byte-identical.
3. **Given** the same arm without the option, **When** it runs, **Then** its JSON and SMF bytes equal those of a run
   before this feature (no `key_report` member, same `smf_sha256`), and equal the run with the option minus
   `key_report`.

---

### User Story 2 - Trace P001 and route the cause (Priority: P1)

**Independent Test**: the recorded trace (specs/889-.../trace.md) with the three arms' reports.

**Acceptance Scenarios**:

1. **Given** the three reports, **When** the declared, stored and estimated keys and the histograms are compared,
   **Then** the trace states which cause holds ((a) the realised notes or stored key change the mode, (b) the notes
   are in the declared mode but the estimator reports the parallel mode, or another cause found), with the numbers,
   and names the follow-up it is routed to (a proposed new id for the lead's next amendment window: a refinement or
   realisation fix, or an MG-736 estimator follow-up).

### Edge Cases

- A constraint set with no key (no key in the prompt): `declared` is null and the report still lists the estimate and
  histogram.
- A realisation with no pitched notes: the estimate is the key module's `undefined` result and every histogram share is
  0; never a guessed key.
- Parser-only stand-ins (P-text, P-hint): the option works the same way (their constraint set comes from the prompt
  parser).
- `--replay` mode: the option does not apply (no realised notes); it is ignored there and the replay output is
  unchanged.
- Drum and percussion tracks are not counted in the histogram (as in the key module).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio lab arm` MUST accept an opt-in boolean option `--key-report`.
- **FR-002**: With the option, the result MUST carry `key_report` with: `declared` (the constraint set's key as the
  arm JSON states it, or null), `stored` (the realised song's key signature, or null), `notes_only` (the MG-736 key
  module's canonical result for the realised song in notes-only mode, default profile and input), `pc_histogram` (12
  duration-weighted shares of the pitched notes, C to B, rounded to 6 decimals), and `mode_agrees` and `tonic_agrees` (true, false, or
  null when either key is missing: whether the declared and the estimated mode, and tonic, agree).
- **FR-003**: The report MUST be deterministic: byte-identical for the same arm, prompt, hints, seed and budget.
- **FR-004**: Without the option the arm's JSON and SMF bytes MUST be unchanged.
- **FR-005**: The command catalog MUST declare the option (type boolean) and the `key_report` output member.
- **FR-006**: A new test `cli.r6_lab_arm_key_report` MUST cover FR-001..FR-004 on P001 seed 2026 for A0, A1 and A2.
- **FR-007**: The P001 trace MUST be recorded with its numbers and routed to a named follow-up.

### Key Entities

- **Key report**: declared key, stored key, notes-only estimate, pitch-class histogram, mode agreement.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 arms (A0, A1, A2) for P001 seed 2026 report the declared key D minor and an estimate.
- **SC-002**: 2 of 2 runs give byte-identical reports.
- **SC-003**: 0 bytes differ in arm JSON and SMF without the option.
- **SC-004**: The trace names one cause with its evidence and one follow-up.

## Assumptions

- The MG-736 key module is the estimator `studio adherence` uses with notes-only evidence; the report calls it with
  the same defaults so its estimate equals what adherence saw.
- Offline: arms A0-A2 and P-text/P-hint use no provider and no budget.
- Fixing the cause is out of scope (a new id); this feature only measures and routes it.
