# Feature Specification: Local-Qwen critique calibration (RP-212)

**Feature Directory**: `specs/rp-212-local-qwen-critique-calibration`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-212 (bound 2026-12-10 from alloc-research.md; steer.md 844e3741f §8 "Research order
after T6 ($0)", item 3). Row: "After-T6 item 3, local model only, 0 USD, on released/bin-root binaries; no build."
Acceptance: "Agreement statistic committed (sha) before the run; calibration table against fixed planted cases; seeds
and model id recorded". Predecessor: T6. Design source: E47 planted-pair construction (`docs/lab/round6/experiments-r6.md`
§E47, frozen, read only): 6 fault classes x 2 sizes, labels from construction, random-locator baseline.

## Context

RC1 measured the deterministic critic on planted faults (E47). The local model (qwen/qwen3.8-27b in LM Studio on
loopback) also writes critiques: the S5a first-pass critic stage of the real-validation runner
(`tests/tools/real_validation.cpp`, system prompt `kS5aSystem` at :3270, call at :3579, commit 07c7fa0f6). How often
that critic names a planted fault, and how often it flags a clean song, is unmeasured. This feature pre-registers a
0-USD calibration: new research-written base songs, the six released planting rules, the frozen S5a prompt, and one
agreement statistic fixed before any send. It runs only after T6 on released binaries, with no build.

Finding that shapes the design (from the released catalog and source, no run): the studio CLI refuses `local:qwen`
for provider sends (studio.provider.unavailable_in_cli), `studio critique run --critic role` runs only on mock or
replay, and `studio critique counterfactual` has no model arm. The only path where local Qwen writes a critique today
is S5a inside `real_validation fullsong`. The runner path is therefore fixed by the clarification below before any
send.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which path sends the critique prompts to local Qwen? → A: Path A if engineering releases by T6 an offline
  command that runs the S5a critic on one song with `local:qwen` (handoff E1). Otherwise path B: a short research
  script in `docs/lab/research-review-audit/rp212/` sends the frozen `kS5aSystem` text (real_validation.cpp at
  07c7fa0f6, sha256 4bb992e81c689534f24bf2b2cbe54a51399088aa0f151057887692816dccade0) with the plan and facts text
  produced by released binaries to LM Studio on 127.0.0.1 only. The choice is recorded as a dated amendment before
  the first send; never `real_validation fullsong`, never a remote endpoint.
- Q: What counts as "the critic flags the fault"? → A: S5a findings cite fact ids, not bar locations. A judgment unit
  is (song version, fault family). The unit is flagged when at least one finding cites a fact whose metric belongs to
  that family (family map fixed in the record before the run). Location is a secondary, scored only if path A gives
  locations.
- Q: Which agreement statistic is primary? → A: Cohen's kappa between the flag (majority over 3 seeds) and the
  construction label over all judgment units, with a song-resampling percentile bootstrap 95% CI (10,000 reps, seed
  20261210). Secondaries: recall per class and size and false-flag rate per family with Wilson 95% intervals,
  off-target flag rate, seed agreement, parse-failure rate, and the same kappa for a facts-only baseline (flag a
  family when any of its facts is marked "!") with the paired bootstrap difference.
- Q: How many songs and seeds? → A: 8 new base songs x 6 classes x 2 sizes = 96 faulted versions plus the 8 clean
  bases (104 prompts), each sent at seeds 1, 2, 3 (312 sends), temperature 0. Units: 96 positive (faulted version,
  its class's family) and 48 negative (clean base, each of 6 families) = 144.
- Q: How are replies that are not valid JSON handled? → A: Counted "unparsed", treated as "no flag" in the primary,
  listed, and a sensitivity kappa excluding them is reported. No resend beyond the 3 registered seeds.
- Q: On path B, what exactly goes into the "Plan" and "Facts" parts of the prompt? → A: Plan = the MGL text of the
  version (base or faulted) as hashed in the record; Facts = the fact lines the released binary produces for that
  version in the S5a format (ids, values, "!" for out-of-band), byte-for-byte as the released facts builder writes
  them (handoff E2). If no released command prints them, path B is not used and the feature waits for path A.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Agreement statistic and protocol fixed before the run (Priority: P1)

**Why this priority**: the acceptance requires the statistic committed by sha before the run.

**Independent Test**: The record states the unit, label, flag rule, family map, primary statistic, CI method and
seed, secondaries, exclusions, model id, temperature, seeds and the runner-path rule; its sha256 is recorded before T6.

**Acceptance Scenarios**:

1. **Given** the record, **Then** the primary statistic and its CI are computable from the stated table alone.
2. **Given** the record, **Then** no run, cells file, entry result or rulings file was read to write it.

### User Story 2 - Fixed planted cases (Priority: P1)

**Why this priority**: the calibration table needs cases fixed before any send.

**Independent Test**: 8 base songs and 96 faulted versions, each with path, sha256, class, size, planting seed and the
released planting command, are listed before the first send.

**Acceptance Scenarios**:

1. **Given** a base song, **Then** it has the tracks every class needs (bass, melody, a second pitched track, drums).
2. **Given** a faulted version, **Then** its class and size come from construction, not from any model reply.

### User Story 3 - Calibration table after T6 (Priority: P2)

**Why this priority**: the result is the table; it needs the released binary and the local model.

**Independent Test**: The table gives per class and size the planted n, flagged n, recall and Wilson 95%; per family
the clean n, flagged n and false-flag rate; the primary kappa with CI; model id, LM Studio version, model file sha256,
seeds and the runner path.

**Acceptance Scenarios**:

1. **Given** the sends, **Then** every one of the 312 has a logged reply or a logged technical failure.
2. **Given** the table, **Then** every statement is a rate with its interval and no quality claim about songs.

### Edge Cases

- LM Studio is not running or the model id differs: no send; the run waits (never a substitute model).
- A send fails technically (timeout, connection refused): retried once as the same send; a second failure is a
  listed exclusion; no exclusion based on a reply's content.
- A planting rule finds nothing to change in a base (for example no bass): that version is "not planted", listed,
  and the base is fixed before any send (new hash).
- The released facts list has no fact for a class's family: that class is "undefined" in the table, decided before the
  run from the family map, not from replies.
- A seed ends in a technical exclusion, leaving 2 seeds: the majority is taken over the seeds that remain; a 1-1
  tie counts as "no flag" and is listed. An unparsed reply counts as a seed with no flag (not an exclusion).
- Seeds or temperature are ignored by the local server: seed agreement is reported as measured; the primary still
  uses the majority of 3.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research record MUST hold the feature: `docs/lab/research-review-audit/rp212-qwen-critique-calibration.md`.
- **FR-002**: The record MUST state the judgment unit, the construction label, the flag rule and the class-to-family
  map before the run.
- **FR-003**: The record MUST state the primary statistic (Cohen's kappa, majority of 3 seeds, 144 units), its CI
  (song-resampling percentile bootstrap, 10,000 reps, seed 20261210) and every secondary.
- **FR-004**: The record MUST state model id qwen/qwen3.8-27b, temperature 0, seeds 1, 2, 3, the max output tokens of
  the S5a stage, loopback endpoint only, and fields to record at run time (LM Studio version, model file sha256).
- **FR-005**: The record MUST fix the runner-path rule (path A if released, else path B with the frozen prompt) and
  require the choice as a dated amendment before the first send.
- **FR-006**: The record MUST list the 8 base songs and 96 faulted versions with hashes, class, size and planting
  command before the first send; bases are new research-written MGL (no RC1, R6-004, sealed or copied music).
- **FR-007**: The record MUST hold the calibration table and kappa slots empty until after T6.
- **FR-008**: Exclusions MUST be technical only (failed send after one retry, unplanted version), counted and listed.
- **FR-009**: 0 USD: no remote provider, no paid key, no `real_validation fullsong`; released or bin-root binaries
  only; no build.
- **FR-010**: Outcome-blind now: no run folder, cells file, lane log result field, entry result or
  rulings-2026-12-10.md read; holdout pruned in every find or grep; no edit to frozen, registered, product or test files.
- **FR-011**: Engineering asks go to `specs/rp-212-local-qwen-critique-calibration/handoff.md`, including the
  CLI refusal of `local:qwen` as a finding.
- **FR-012**: The record MUST NOT contain a quality claim about songs or a claim that Qwen "listens"; rates are
  agreement with planted labels only.
- **FR-013**: On path B the prompt MUST be the frozen system text plus the user text "Plan:", a newline, the version MGL,
  a newline, "Facts:", a newline and the released facts text (as real_validation.cpp:3579 builds it), hashed per send; no other wording.

### Key Entities

- **Base song**: id, path, sha256, tracks present.
- **Faulted version**: base id, class, size, planting seed, command, path, sha256, planted (yes/no).
- **Send**: version id, seed, reply sha256, parsed (yes/no), cited fact ids, technical failure.
- **Judgment unit**: version id, family, label (0/1), flags per seed, majority flag.
- **Calibration row**: class, size, n, flagged, recall, Wilson 95%; family, clean n, false flags, rate, Wilson 95%.

## Success Criteria *(mandatory)*

- **SC-001**: The protocol and statistic are recorded with a sha256 before T6.
- **SC-002**: 104/104 versions are hashed before the first send.
- **SC-003**: 312/312 sends are logged (reply or technical failure).
- **SC-004**: The table fills every slot for every class, size and family, or marks it "undefined" with the reason.
- **SC-005**: 0 USD spent; 0 quality claims.

## Assumptions

- LM Studio with qwen/qwen3.8-27b is available on loopback after T6 (owner's local model choice).
- A released command plants the six classes into a song file (`studio critique counterfactual` plants internally;
  whether it writes the faulted song is a handoff ask). If no released command writes it, research plants by hand
  following the class rules in `src/analysis/critique_faults.cpp` (read only), recorded as an amendment before any send.
- Times are EST. The research lead commits.
