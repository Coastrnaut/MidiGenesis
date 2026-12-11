# Feature Specification: GEN adapter c, G5 replay, G6 complete mock F16, G7 receipts

**Feature Branch**: `round8/specs` (spec folder `specs/1147-mg-1147-gen-adapter-c-g5-replay-g6-complete`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1147 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "GEN adapter",
slices G5-G7; research table row B2; priority P1; batch S1). Scope as drafted: "G5 deterministic replay on disjoint
fixtures, no cross-cell cache; G6 complete mock F16 (16/16 windows; 15/16 is a fail); G7 receipts written into the
MG-1134 log. Census replay is an AC here, not an id (R9). Guard: census/mock runs pause in quiet windows and never touch
the frozen bin-root." Acceptance as drafted: `gen.replay_no_cache`, `gen.mock_f16_complete`: replay byte-equal; planted
cross-cell cache hit fails; 15/16 mock fails; receipt rows present in the 1134 tool-result log. Research sources
(research/paper): b85-r6-research-input.md §6.3 conditions 5, 7 and 8; b19-study400-design-v2.md §2.3 (F16 form: 4
tracks, 32 bars, 16 eight-bar windows, all model-written); steer 93335f23b §13.R12 and the T07 tool-result log row.
Predecessors: MG-1146 (G3, G4), MG-1134 (FS-C records, tool-result log and lineage sidecar). MG-1152 (F0b-4 receipt)
depends on the G6 mock built here.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Does a "complete" mock F16 run need every window accepted on its first attempt? → A: No. Complete means 16 of 16
  windows model-written and accepted within the frozen repairs (2); first-attempt acceptance is the study's outcome
  measure, not a completeness condition.
- Q: May a GEN tool reuse its own output inside one cell (for example the same call twice in one attempt)? → A: No
  output cache of any scope; every call is computed again from its snapshot. This is the simplest rule to prove and the
  replay test checks it.
- Q: Which arms does the mock F16 run cover here? → A: The T arm with GEN tools only; the P and P+ mock paths belong to
  MG-1127/MG-1133 and MG-1144. MG-1152 runs both arms on top of these mocks.
- Lead decision 2026-12-10 (reversible): the quiet window and protected roots follow the one machine-wide convention
  of MG-1145 and MG-1152: the marker file `.claude/worktrees/build-tokens/quiet-window` in the main checkout, with
  protected roots listed in it or in the sibling `protected-roots.txt`; `MG_QUIET_WINDOW` and `MG_PROTECTED_ROOTS`
  are test overrides only. Both entry points here call MG-1145's guard.
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 pass (replay all equal, F16
  `complete`); 5 fail (a replay mismatch; F16 `incomplete`, `gen.input_ceiling` or `gen.receipt_count`); 7 refusal
  (the MG-1145 guard, an unreadable or missing run log); 2 usage; 1 only for an internal error. This replaces the
  earlier 1 for a fail and 2 for a guard refusal or unreadable log.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who needs every GEN tool output to be reproducible and traceable for the Q10 lineage
check, and the engineering lead, who must show that the whole F16 song completes on the mock path before a paid pilot.

### User Story 1 - Tool outputs replay byte for byte, with no cache shared between cells (Priority: P1)

The same logged arguments, seed and snapshot give the same tool output on replay. No tool output computed for one cell
is reused in another.

**Why this priority**: G5; b85 condition 7, and a cross-cell cache would leak one arm's or brief's work into another.

**Independent Test**: `gen.replay_no_cache`: replay every logged tool call of a mock F16 run on two disjoint fixture
sets; outputs are byte-equal to the log; a planted cross-cell cache hit makes the test fail; spy 0.

**Acceptance Scenarios**:

1. **Given** a logged tool call (tool, arguments, seed, snapshot revision hash, handler digest), **When** it is
   replayed, **Then** the output is byte-equal to the logged output hash.
2. **Given** two cells with identical arguments but different snapshots, **Then** each output is computed from its own
   snapshot; a planted shared cache that returns the first cell's output to the second fails the test.
3. **Given** the census of MG-1145 run twice on the same build, **Then** both documents are byte-equal (census replay).

---

### User Story 2 - The mock F16 song is complete only at 16 of 16 windows (Priority: P1)

A mock run of the F16 form in the T arm, with tools, writes all 16 windows through the model path, inside the request
bound N = 3 with the MG-1101 final turn counted. A run with 15 of 16 windows is a failure, not a partial pass.

**Why this priority**: G6; b85 condition 8 (route feasibility); MG-1152 builds on this mock.

**Independent Test**: `gen.mock_f16_complete`: the scripted mock calls a tool, uses its output and answers inside N;
16/16 windows accepted gives pass; a planted script that fails one window gives fail with the window named.

**Acceptance Scenarios**:

1. **Given** the F16 brief and the scripted GEN mock, **When** the T arm runs, **Then** 16 of 16 windows are written by
   the model path (no native fill), each within N = 3 requests per attempt, and the run is "complete".
2. **Given** one window planted to fail every attempt, **Then** the run is "incomplete 15/16", the failed window is named,
   and the test treats it as a fail.
3. **Given** the worst-case input of a request with all tool definitions, **Then** it fits the run's input ceiling, and
   the mock run records it.
4. **Given** any mock run, **Then** the spy counts 0 real sends and no key file is read.

---

### User Story 3 - Every tool call leaves a receipt in the tool-result log (Priority: P1)

Each GEN tool call writes one receipt row into MG-1134's tool-result log: what was offered, called and delivered, with
digests, so the lineage check can trace every note that came from a tool.

**Why this priority**: G7; b85 condition 5 (Q10 lineage needs logged outputs with ids and handler digests).

**Independent Test**: after a mock F16 run, the receipt rows in the 1134 log equal the tool calls made (count and
order), and each has the required fields; a planted missing receipt fails.

**Acceptance Scenarios**:

1. **Given** a tool call, **Then** one receipt row records: cell, window, attempt, request index, tool name, call id,
   schema digest, handler digest, arguments hash, output hash, output bytes kept (within MG-1134's retention rule),
   outcome (delivered, refused with code) and order number.
2. **Given** a refused call (G2 or G4 code), **Then** its receipt records the refusal code and no output.
3. **Given** the log, **Then** receipt count equals the tool-call count in `result.json` per window.

### Edge Cases

- A tool output larger than the retention limit: the receipt keeps the hash and size, and the kept bytes follow
  MG-1134's safe-retention rule; replay compares hashes.
- A tool that uses a random source: it must take the logged seed; a tool that cannot be replayed is not offerable.
- A window whose final answer comes from the MG-1101 final turn: counted as model-written; it has no tool receipts.
- A quiet window is active: mock and replay runs do not start; the frozen bin-root is never read or written.
- Runs without the GEN route keep today's records byte-identical.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Replaying a logged GEN tool call with its logged arguments, seed and snapshot MUST give a byte-equal
  output (same output hash).
- **FR-002**: Tool outputs MUST NOT be cached or reused at any scope (across cells or within one); every call computes
  from its own cell's snapshot.
- **FR-003**: A replay check MUST run on two disjoint fixture sets (no snapshot revision hash shared between the sets)
  and MUST fail on a planted cross-cell cache hit.
- **FR-004**: Running the MG-1145 census twice on one build MUST give byte-equal documents (census replay).
- **FR-005**: A scripted GEN mock MUST exist that, in the T arm on the F16 form, calls a tool, uses its output and
  answers inside N = 3 requests per attempt with the MG-1101 final turn counted.
- **FR-006**: A mock F16 run of the T arm MUST report "complete" only when 16 of 16 windows are model-written and
  accepted within the frozen repairs (initial attempt plus 2 repairs); the report MUST give the planned, model-written
  and accepted window counts; any lower
  count MUST be reported as incomplete with the failed windows named, and the test MUST treat it as a fail.
- **FR-007**: The mock run MUST record the worst-case serialized input of a request with all tool definitions and check
  it against the run's input ceiling (MG-1127's request-byte bound as applied on the GEN route by MG-1145); a request
  over it makes the run incomplete with `gen.input_ceiling`.
- **FR-008**: Every GEN tool call MUST write one receipt row into MG-1134's tool-result log with the fields of US3-1;
  refused calls record their code and no output.
- **FR-009**: The receipt count per window MUST equal the tool-call count in `result.json`; refused calls count as tool
  calls (MG-1146 FR-008) and have receipts; a mismatch makes the run fail with `gen.receipt_count` naming the window.
- **FR-010**: Mock and replay runs MUST NOT start during a quiet window and MUST NOT touch the frozen bin-root or the
  reserve-build binaries.
- **FR-011**: All tests MUST use the mock adapter and the transport spy (0 real sends).
- **FR-012**: The run MUST keep the exact validated snapshot each GEN call read, addressed by its revision hash, so replay
  needs nothing else; replay MUST refuse a call whose snapshot is missing or altered (`gen.replay_snapshot_missing`) or
  whose handler digest differs on the replaying build (`gen.replay_digest_mismatch`), and a differing output hash is
  `gen.replay_mismatch`; each refusal names the receipt's order number. A refused call replays by repeating its code.
- **FR-013**: Receipts MUST NOT hold keys, credentials, request headers or raw transcripts; kept output bytes follow
  MG-1134's retention rule and hashes are always kept.

### Key Entities

- **Replay**: re-running a logged tool call from its receipt and comparing output hashes.
- **Mock F16 run**: the T arm on the 16-window form with the scripted GEN mock.
- **Receipt**: one row per tool call in the MG-1134 tool-result log.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of logged tool calls replay byte-equal on both fixture sets; the planted cache hit fails.
- **SC-002**: The mock F16 run is complete at 16/16 with 0 sends; the planted 15/16 run fails naming the window.
- **SC-003**: Receipt rows equal tool calls in count and order for every window; a planted missing receipt fails.
- **SC-004**: Two census runs on one build are byte-equal.
- **SC-005**: Existing fullsong and tool-loop tests pass unchanged.

## Assumptions

- The F16 brief and form come from MG-1133; the tool-result log schema, retention rule and lineage sidecar come from
  MG-1134 (FS-C owns the schema; this feature only writes GEN receipts into it).
- Snapshot identity and refusal codes come from MG-1146; caps, census, the input-ceiling enforcement and the quiet-window
  and bin-root guard from MG-1145 (this feature calls that guard and adds no second one).
- The final turn without tools (counted inside N) comes from MG-1101.
- Research runs the Q10 lineage check on these receipts (NE5', MG-1149); this feature only produces them.
