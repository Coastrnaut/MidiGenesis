# Feature Specification: Deterministic agent-free operator replay

**Feature Branch**: `feat/mg-716-740-robust-replay` (group branch; lead rule 2026-12-05: about 5 related features per slot branch)

**Created**: 2026-12-06

**Status**: Draft

**Input**: MG-740 (R6-185), theme T30 (Claude Code sessions as experiment operators); Spec Kit prompts
docs/lab/round6/prompts.md#r6-185. Predecessors MG-737 (R6-184, hash-chained operator transcript version 1), MG-697
(R6-070, `studio run` / `studio replay`), MG-651, MG-652. Informs paper reasons C20-R1, C20-R4, C20-R3 (inventory.md);
moves no claim reason. Basis: Chen et al. 2015 (doi:10.1145/2790077); O'Callahan et al. 2017 (arXiv:1705.05937, record
and replay for re-execution); Collberg and Proebsting 2016 (doi:10.1145/2812803, repeatability is shown by re-running).
Offline, 0 USD.

## Clarifications

### Session 2026-12-06

- Q: What may differ between the recording and the replay? → A: Only the frozen volatile list in
  scripts/experiments/studio_volatile.json (later reused by the evidence bundle); anything else is a mismatch.
- Q: What happens on a different build? → A: Replay compares the build identity in the header (source commit, preset,
  compiler full version, as for the R6-230 evidence build; never the binary sha256, which is informational) and
  refuses (exit 7, diagnostic `replay.build_mismatch`) on a different build unless `--cross-build` is given, which
  labels the report cross-build and never counts as identity evidence.
- Q: How are rejected requests replayed? → A: As rejections: the replay checks the same request is rejected with the
  same diagnostic code.
- Q: Does any test need a live Claude Code session? → A: No. Tests drive the wrapper, client, freeze step and replay with
  constructed JSON fixtures and a scripted non-LLM session driver (tests/r6/operator/driver/) that plays the research
  session's steps (scaffold, write script from templates, freeze, run); no live Claude session, provider API key or app
  budget is needed for pass. A run from a live desktop-app session is an optional extension (not part of pass; needs a
  new owner cap).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-execute a recorded operator session with no agent (Priority: P1)

The lead verifying evidence takes an operator session transcript (`mg.r6.operator.transcript/1`, written by the
operator wrapper `op`) and runs `op replay` on it. The replay verifies the hash chain, recreates a fresh scratch
directory from the session's recorded inputs (fixture copies checked by sha256), re-executes every recorded command in
order with no agent, through the same command templates, and compares each step's non-volatile results with the
recording. It writes a report with per-step identity and, for a differing step, the first differing field.

**Why this priority**: the agent is removable from the evidence chain only if the recorded command list alone
reproduces every non-volatile result.

**Independent Test**: `governance.r6_operator_replay_identity` and `cli.r6_operator_replay`.

**Acceptance Scenarios**:

1. **Given** an unmodified fixture transcript recorded on this build, **When** it is replayed into a fresh directory,
   **Then** every step is reported `identical`, the replay outcome is `replayed` and the report marks it as identity
   evidence (100% of steps).
2. **Given** a transcript whose chain is broken (an edited record), **When** replay is asked, **Then** it refuses
   before re-executing anything, naming the first broken record (the MG-737 verify outcome and reason).
3. **Given** a transcript recorded on another build (different source commit, preset or compiler full version),
   **When** replay runs without `--cross-build`, **Then** it refuses with exit 7 and diagnostic
   `op.replay.build_mismatch`; **When** run with `--cross-build`, **Then** the report is labelled cross-build and never
   counts as identity evidence.
4. **Given** a step that the original session ran as a studio script (`studio run`), **When** it is replayed, **Then**
   the script's transcript is additionally checked line by line with `studio replay`.

---

### User Story 2 - Mismatches are reported, not hidden (Priority: P1)

**Why this priority**: the failure line of the feature: a nondeterministic step or an edited input must never pass.

**Independent Test**: `governance.r6_operator_replay_detects`.

**Acceptance Scenarios**:

1. **Given** a session with a planted nondeterministic step (a studio step run without `--clock`, so the host stamps
   its revision with the current time), **When** it is replayed, **Then** that step is reported `mismatch` with the
   first differing non-volatile field named (`stdout_sha256` or `envelope_revision`), and the outcome is
   `replay_mismatch`.
2. **Given** a session whose input fixture was edited after recording, **When** it is replayed, **Then** the first
   step that reads it is reported `mismatch` with the differing field named (for a studio step `stdout_sha256` or
   `envelope_content_hash`), and the outcome is `replay_mismatch`.
3. **Given** a field on the frozen volatile list (start and end time, duration, host name, absolute path, process id,
   executable sha256 of a build tree), **When** only that field differs, **Then** the step stays `identical`; any field
   not on the list that differs is a mismatch.
4. **Given** a recorded rejected request (a `rejected` record), **When** replayed, **Then** the replay checks that the
   same request is rejected with the same diagnostic code; a request that is now accepted, or rejected with another
   code, is a mismatch.

---

### User Story 3 - Replay contacts no provider beyond the recorded arm (Priority: P2)

**Why this priority**: an agent-free replay must not become a new, unrecorded provider call (offline default, no silent
provider switch).

**Independent Test**: `cli.r6_operator_replay` (provider census of the replayed argv).

**Acceptance Scenarios**:

1. **Given** a transcript whose steps name the mock or replay provider arm, **When** replayed, **Then** the replay
   uses exactly those arms and no other provider; a step naming any other provider is refused before it runs
   (`op.replay.provider_refused`) and reported.
2. **Given** any replay, **When** it completes, **Then** zero outbound connections were made and 0 USD spent.

### Edge Cases

- A transcript with no child steps replays as `replayed` with 0 steps and says so.
- A version 0 transcript (unchained, MG-729) is refused for identity replay (chain required).
- A step that timed out or crashed in the recording is replayed and compared on its recorded exit code.
- A recorded output file that is missing on replay is a mismatch on field `files`.
- Replay never rewrites or removes a recorded record: it appends its own replay children and verdict to the chain
  (the audit trail of the replay) and writes the fresh scratch directory and its report.
- Diagnostic codes of the wrapper carry the `op.` prefix required by the transcript schema's code pattern (MG-737), so
  the clarified `replay.build_mismatch` is emitted as `op.replay.build_mismatch`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `op replay` MUST verify the transcript's chain (MG-737 verification) and refuse an unverified or
  unchained transcript before any step runs (exit 7, `op.replay.unverified`, naming the verify outcome, record and
  reason); a missing session or transcript exits 3.
- **FR-002**: Replay MUST compare the build identity of the header (source commit, preset, compiler full version)
  with the replaying build and refuse a different build with exit 7, `op.replay.build_mismatch`, unless `--cross-build`
  is given; a cross-build report is labelled and never counts as identity evidence. The binary sha256 is informational
  and never compared.
- **FR-003**: Replay MUST recreate the scratch directory fresh (a given `--fresh` directory must be new or empty,
  otherwise exit 7 `op.replay.fresh_not_empty`; the default replay folder inside the session is recreated) and copy in
  the session's operator-placed inputs, listing each with its sha256 in the report.
- **FR-004**: Replay MUST re-execute the recorded commands in order through the same command templates, with no agent,
  never retrying a step.
- **FR-005**: Per step, replay MUST compare exit code, stdout sha256, output file sha256 (per file), studio revision
  content hash and runner result hash, ignoring only fields on the frozen volatile list.
- **FR-006**: The volatile list MUST be the frozen, versioned file scripts/experiments/studio_volatile.json, which the
  evidence bundle reuses; anything not on it that differs is a mismatch.
- **FR-007**: Studio script steps MUST additionally be checked line by line with `studio replay`.
- **FR-008**: Recorded rejected requests MUST be replayed as rejections (re-validated without starting any process)
  and compared on their diagnostic code; a request refused as secret-like keeps no argument values, so it is reported
  `withheld` (counted, never a mismatch and never identity evidence for that request).
- **FR-009**: The report MUST give per step `identical` or `mismatch` with the first differing field, and an overall
  outcome `replayed` (every step identical) or `replay_mismatch` (the MG-729/MG-737 outcome names), with
  `cross_build` and `identity_evidence` flags; a result counts as operator evidence only when the outcome is
  `replayed` and `identity_evidence` is true (same build).
- **FR-010**: Replay MUST contact no provider other than the recorded mock or replay arm, make zero outbound
  connections and spend 0 USD.
- **FR-011**: The feature MUST change no product code (scripts, tests and docs only), and the replay is documented in
  the operator documentation (replay.md).

### Key Entities

- **Volatile list** (`mg.r6.volatile/1`): field names and argv/value patterns that may differ between runs.
- **Replay report** (`mg.r6.operator.replay/1`): transcript head, build identity and cross-build flag, per step
  {seq, template, verdict, first differing field, recorded and replayed values of that field}, outcome.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of steps of every unmodified fixture transcript replay as `identical` on the same build.
- **SC-002**: 100% of planted defects (time-printing stub, edited fixture, changed rejection code) are reported as
  mismatches with the step and field named.
- **SC-003**: 0 providers contacted outside the recorded arms; 0 outbound connections; 0 USD.
- **SC-004**: `ctest -R "^(governance\.r6_operator_replay_identity|governance\.r6_operator_replay_detects|cli\.r6_operator_replay)"`
  reports 3 tests, all passing.

## Assumptions

- MG-737's transcript version 1 (chain, provenance, rejected records, `op verify --chain`) is the input format; this
  feature reads its records and never changes their shape.
- Fixture transcripts are produced in the tests by a scripted non-LLM session driver (tests/r6/operator/driver/); no
  live Claude Code session,
  provider key or app budget is needed. A replay of a live desktop-app session is an optional extension.
- A replay on another machine with the same build identity is the same build (binary sha256 differs by design).
