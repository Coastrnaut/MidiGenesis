# Feature Specification: Kit operation registry, modes and paired plan (MG-1043)

**Feature Branch**: `round8/mg-1042-1110-expkit` (spec folder `specs/1043-mg-1043-kit-operation-registry`)

**Created**: 2026-12-09

**Status**: Draft (pipelined: specify..analyze; implement waits for MG-1042 implement; live-mode guard at X06)

**Input**: User description: "MG-1043 (F46 KIT-02, group G10): versioned native operation registry and modes for
the experiment kit: `kit plan` (attempt ids, pairing, seeded interleaved per-brief arm order over up to eight arms)
and `kit run` over registered operations; zero transport or refusal under mock/dry/replay/offline; environment
mismatch before any call; real CLI boundary, serialization parity, cancel during write, overhead trace. Acceptance
R8F29-AC02, AC03, R8F30-AC01..AC06."

Sources: round8-plan.md entry MG-1043; round8-master-plan.md 5.1, 5.1.1, 5.2, 5.3, 5.4 (KIT-02) and section 6
(R8F29-AC02/AC03, R8F30-AC01..AC06); F46 planning note sections 3.2, 6; fold register rows "FB-011 seeded
interleaved per-brief arm order" and "Eight-arm seeded order (extends FB-011)" (findings-backlog FB-011 at 88ef63c85;
`option3-400-proposal.md` at f0037281d, sections 3 and 4); `design-gap-routes.md` at f7dbb4411 sections 2.3, 4.6,
6.8 (the S, W and S-nolock operations are registered by their own feature, MG-1109, through this registry).

## Clarifications

### Session 2026-12-09

- Q: Where does `kit plan` get the briefs, and how is a brief identified? → A: From `--briefs FILE`, a brief-set
  file whose sha256 must equal the brief-set catalog row of the definition's `brief_set` (`evidence.kit.brief_set_hash`
  otherwise); the brief index is its position in that file.
- Q: How is each attempt's `brief_seed` derived? → A: By the same registered generator `mg.kit.order/1` from (master
  seed, brief index, definition seed), recorded in the plan, so S9-6 (c) can recompute both the seed and the order.
- Q: Which file records attempt outcomes in this feature? → A: `attempts.jsonl` in the run folder, appended through
  the existing durable journal append (one line per status change); MG-1044 adds lineage and integrity fields to the
  same lines.
- Q: What does a `dry_run` attempt record as its worst case before MG-1079 exists? → A: The planned call count and
  the operation's declared maximum output size; `worst_usd` is recorded as `unpriced` until MG-1079 (X06) adds
  prices. No figure is invented.
- Q: What is the "old runner result" for parity and overhead? → A: A checked-in planted copy of an `mg_evidence run`
  result and run folder listing for one offline dev entry fixture, captured once with a recorded command line; the
  test never runs the old runner against real evidence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Plan attempts with a seeded, interleaved arm order (Priority: P1)

A research operator runs `kit plan` on a validated definition (MG-1042) with a master seed. The plan lists every
attempt that will be made: one per brief x seed x arm, each with a stable attempt id, its pairing unit and its
`arm_order_index`. Within each brief the arms run in a permutation derived from the master seed by one registered
generator, so arm order is not confounded with time (FB-011). The plan is a file; running it later uses exactly this
order.

**Why this priority**: the 400 USD study's global fidelity check expects the arm order derived from the master seed
(FB-011, blocks the study); every later kit step works from the plan.

**Independent Test**: plan a planted eight-arm definition over three briefs with a fixed master seed; compare each
brief's order with the precomputed permutation (hand-written golden, confirmed by an independent short oracle);
plan twice and compare bytes.

**Acceptance Scenarios**:

1. **Given** a definition with arms B, C, A, R0, S, W, S-nolock and D, three briefs, one seed and master seed 20261209,
   **When** `kit plan` runs, **Then** each brief's recorded arm order equals the golden permutation and every attempt
   carries `arm_order_index` 0..7.
2. **Given** the same inputs, **When** `kit plan` runs twice, **Then** the two plan files are byte-identical.
3. **Given** a different master seed, **When** `kit plan` runs, **Then** at least one brief's order differs, and the
   orders still equal the generator's values for that seed.
4. **Given** a plan file whose order was edited by hand, **When** `kit run` loads it, **Then** it refuses with
   `evidence.kit.plan_tampered` before any operation runs (the plan carries its own sha256 and the seed derivation).

---

### User Story 2 - No send in mock, dry, replay or offline modes (Priority: P1)

An operation that would contact a provider receives a transport seam, never a network client. In
`offline_development`, `mock`, `replay` and `dry_run` modes the seam is a counting spy that never sends; a definition
requesting `paid` or `local_model` is refused before any operation runs until a separate authorization record exists
(MG-1078, at X06). The mode is never inferred from paths, environment variables or which files exist.

**Why this priority**: R8F29-AC02 (zero transport or refusal; no hidden path inference); the paid window and the
offline-default rule.

**Independent Test**: run a planted definition containing a provider-using mock operation in each of the four
no-send modes and read the spy counters (real sends 0); request `paid` and `local_model` and expect a refusal with no
operation started.

**Acceptance Scenarios**:

1. **Given** mode `mock`, **When** `kit run` executes an operation that uses the transport seam, **Then** the spy
   records the mock calls and 0 real sends, and the result says `mock` (a mock result is never reported as a model
   result).
2. **Given** mode `dry_run`, **When** `kit run` executes, **Then** no operation produces output, every attempt is
   `not_sent` with its planned worst-case figures, and real sends are 0.
3. **Given** `requested_mode` `paid` (or `local_model`) and no authorization record, **When** `kit run` starts,
   **Then** it refuses with `evidence.kit.authorization_missing`, every attempt is recorded `not_run`, and no operation
   function is entered.
4. **Given** a bin folder or a provider key file beside the definition, **When** `kit run` starts in any mode,
   **Then** the mode and every path used come only from the definition and the command line (the trace shows no
   other file opened).

---

### User Story 3 - Environment mismatch stops before any call (Priority: P1)

The run is given an environment pin (build id, tool version, platform, operation versions). Before the first
operation, `kit run` compares the pinned fields with the actual environment. A pinned-field difference makes every
attempt `not_run` with reason `environment_mismatch` and names the field. A difference only in report-only fields
(host name, CPU count, temp folder) is recorded and allowed.

**Why this priority**: R8F29-AC03 (not_run/environment_mismatch before call; reported-only difference allowed;
evidence matrix).

**Independent Test**: a matrix of planted environment pins: each pinned field changed alone (refused, field named,
0 operations entered) and each report-only field changed alone (runs, difference recorded).

**Acceptance Scenarios**:

1. **Given** a pin whose `tool_version` differs from the running tool, **When** `kit run` starts, **Then** every
   attempt is `not_run` with `environment_mismatch: tool_version` and no operation is entered.
2. **Given** a pin whose `host` differs, **When** `kit run` starts, **Then** the run proceeds and the result lists the
   report-only difference.

---

### User Story 4 - Native operations and a real CLI boundary (Priority: P1)

The registry holds versioned operations, each a fixed native function with typed input and output. The first ones:
`generate_strategy/1` (a thin adapter over the existing strategy registry run with a named seed substream),
`null_base/1` (the R0 null control: the base song is the output) and `cli_export/1` (exports through the real studio
executable as a child process with a timeout). Baseline and candidate arms use the same interface. A failing
iteration never erases earlier attempts.

**Why this priority**: R8F30-AC01 (native generation, fixed seed, invalid input fails), AC02 (loop failure keeps prior
attempts with the exact failure), AC03 (real executable, bounded status, cleanup; no direct-call substitution).

**Independent Test**: run a fixed-seed synthetic definition twice (same MIDI sha256 as the golden); plant an invalid
strategy parameter (fails with the operation's code); plant a failure at attempt k=3 of 6 (attempts 1-2 kept,
attempt 3 failed with the code, 4-6 still run); run `cli_export/1` against a planted child that sleeps past the
timeout and one that exits 3.

**Acceptance Scenarios**:

1. **Given** a fixed seed and a synthetic brief, **When** `generate_strategy/1` runs twice, **Then** both outputs
   have the golden MIDI sha256.
2. **Given** attempt 3 of 6 fails, **When** the run ends, **Then** attempts 1-2 are `ok`, attempt 3 is `failed` with
   the operation's error code and message, and 4-6 ran; the run status is `completed_with_failures`, never `ok`.
3. **Given** a child that sleeps past the operation timeout, **When** `cli_export/1` runs, **Then** the child is
   killed, the attempt is `timeout`, its partial output is removed and no child process remains.
4. **Given** a child that exits 3, **When** `cli_export/1` runs, **Then** the attempt is `child_failed` with exit code
   3 and the child's last stderr line (redacted), and the test proves a real process ran (its marker file exists).

---

### User Story 5 - Results keep their contract; cancel leaves no half-accepted output (Priority: P2)

The run result (`mg.kit.result/1`) has a fixed field order and types. A comparison with the current entry runner's
result for the same fixture lists every difference; only differences named in an approved-difference file pass.
Stopping the run while an artifact is being written never leaves an accepted partial artifact; the next run records
the interrupted attempt as failed and continues.

**Why this priority**: R8F30-AC04 (serialization parity; schema difference approved), AC05 (cancel during write).

**Independent Test**: compare the kit result with the old runner's result on the planted fixture against the
approved-difference file (pass), then with one unapproved difference added (fail naming it); stop the run at the
write pause point with the process-kill helper and resume.

**Acceptance Scenarios**:

1. **Given** the approved-difference file, **When** the parity check runs, **Then** it passes and lists each approved
   difference; **Given** one more unlisted difference, **Then** it fails naming that field.
2. **Given** the run is killed at the artifact-write pause point, **When** `kit run --resume` runs, **Then** no
   partial artifact is listed as accepted, the interrupted attempt is `failed` with `interrupted`, and the remaining
   attempts complete.

---

### User Story 6 - Overhead is counted, not assumed (Priority: P3)

Each run records how many processes it started and how many layers each operation passed through (kit to operation
function, kit to child executable). The same fixture through the old entry runner and the kit gives two counts; the
report states them side by side and never drops an evidence step to reduce them.

**Why this priority**: R8F30-AC06 (fewer layers/processes if achieved; no evidence skipped). No timing is measured.

**Independent Test**: run the planted fixture through both paths; compare the recorded counts and check the kit's
attempt and artifact counts equal the old runner's.

**Acceptance Scenarios**:

1. **Given** the same fixture, **When** both paths run, **Then** the report lists process and layer counts for each
   and the kit's evidence items (attempts, artifacts, checks) are not fewer than the old runner's.

### Edge Cases

- A plan for zero briefs, an arm count above 16 or a brief count above 10,000 is refused (`evidence.kit.range`).
- Two arms with the same operation and parameters are allowed (a replicate design) but get distinct attempt ids.
- A master seed outside 0..2^63-1 or given as a non-integer is refused (amendments/002.md: the plan stores it as a
  JSON integer).
- An operation version missing from the registry at run time (plan made by a newer tool) is refused before any
  attempt (`evidence.kit.operation_unknown`).
- A resume with a plan whose sha256 differs from the run folder's recorded plan is refused (`plan_tampered`).
- The run folder must be new or a resumable run of the same plan; any other existing content is refused.
- A child that writes outside its given output folder is detected by a folder listing after the attempt and the
  attempt is `failed` with `output_escape`.
- Cancel by the operator (Ctrl+C) is treated like a kill at the current point: the attempt is recorded `failed`
  (`evidence.kit.interrupted`) on the next start, never `ok` (amendments/002.md).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The kit MUST hold a registry of operations, each with a stable `id`, integer `version`, `mechanism`
  label (M1-M8 of S9-5 where it applies, else `none`), `route` (`none`, `paid` or `loopback`), typed input and
  output, and a flag saying whether it uses the transport seam; ids and versions are unique.
- **FR-002**: `mg_evidence kit operations --out FILE` MUST write the registry as `mg.kit.operations/1` (the catalog
  MG-1042's validator reads), sorted by id and version.
- **FR-003**: `kit plan --definition FILE --operations FILE --brief-sets FILE --briefs FILE --master-seed N --out
  FILE` MUST write `mg.kit.plan/1`: definition sha256, master seed, generator id `mg.kit.order/1`, and one attempt per
  brief x seed x arm with `attempt_id` (`<definition id>-<brief index>-<seed>-<arm id>`), `unit`, `pair_key`,
  `arm_order_index`, and `brief_seed`; the plan carries its own sha256.
- **FR-003a**: `--briefs FILE` MUST hash to the brief-set catalog row of the definition's `brief_set`
  (`evidence.kit.brief_set_hash` otherwise); `brief_seed` is derived by `mg.kit.order/1` from (master seed, brief index,
  definition seed) and recorded.
- **FR-004**: The per-brief arm order MUST be the permutation produced by the registered generator `mg.kit.order/1`
  from (master seed, brief index); the generator is a documented deterministic shuffle so research can recompute it
  independently; up to 16 arms.
- **FR-005**: `kit run --plan FILE --run-dir DIR [--environment FILE] [--resume]` MUST run attempts in plan order,
  brief by brief, using the recorded arm order, and refuse a plan whose content does not match its recorded sha256
  (`evidence.kit.plan_tampered`) before any operation runs.
- **FR-006**: Operations MUST reach providers only through the transport seam. In `offline_development`, `mock`,
  `replay` (reading recorded responses is MG-1044's; here the mode only routes to the spy) and `dry_run` the seam is a counting spy with real-send count 0; the run result reports the spy counts.
  `mock` results are labelled `mock`; `dry_run` produces no output and records `not_sent` with the planned call count,
  the declared maximum output size and `worst_usd` = `unpriced` (prices arrive with MG-1079).
- **FR-007**: `requested_mode` `paid` or `local_model` MUST be refused with `evidence.kit.authorization_missing`
  before any operation is entered, recording every attempt `not_run`; a live guard that accepts an authorization
  record lands at X06 with MG-1078 and is out of scope here.
- **FR-008**: The run MUST take mode, paths and executables only from the definition and the command line; it reads
  no environment variable for them and infers nothing from file presence; `--trace-opens` (MG-1042) lists every
  opened file.
- **FR-009**: Before the first operation, `kit run` MUST compare the environment pin (`mg.kit.environment/1`:
  pinned fields `build_id`, `tool_version`, `platform`, `operation_versions`; report-only fields `host`, `cpu_count`,
  `temp_dir`) with the actual values; a pinned difference sets every attempt `not_run` with
  `environment_mismatch: <field>` and enters no operation; report-only differences are recorded and allowed. A pinned mismatch is not a refusal: exit 0, run status
  `not_run`.
- **FR-010**: The first registered operations MUST be `generate_strategy/1` (strategy id, role, bars, parameters,
  seed substream named by the attempt id; uses the existing strategy registry, no second registry), `null_base/1`
  (output = base song bytes; M4) and `cli_export/1` (real studio executable path given on the command line, child
  process with a per-operation timeout, default 300 s, at most 900 s).
- **FR-010a**: Attempt outcomes MUST be appended to `attempts.jsonl` in the run folder through the existing durable
  journal append, one line per status change.
- **FR-011**: A failed attempt MUST NOT stop the run or change earlier attempts; the run status is `ok` only when
  every attempt is `ok`, else `completed_with_failures`; each failure records the operation's error code and message.
- **FR-011a**: The run status MUST be one of `ok`, `completed_with_failures`, `not_run` (environment mismatch) or
  `refused` (refusal before any operation).
- **FR-012**: Child processes MUST be started through the existing bounded process helper (real kill and restart);
  a timeout kills the child and its descendants, removes the attempt's partial output and records `timeout`; a
  non-zero exit records `child_failed` with the exit code and the last redacted stderr line; a test may not replace
  the child with a direct function call. "Redacted" means the existing evidence redaction (key-like tokens, user
  home paths and host names replaced) is applied and the line is cut to 300 characters. A child that writes outside
  its output folder (found by listing the run folder after the attempt) makes the attempt `failed` with `output_escape`.
- **FR-013**: The run result `mg.kit.result/1` MUST have a documented field order and types; `kit parity --kit FILE
  --old FILE --approved FILE` compares it with the old entry runner's result and fails on any difference not listed
  in the approved-difference file (`mg.kit.approved_differences/1`).
- **FR-014**: Artifacts MUST be written to a temporary name and renamed only after the write completes; a kill at the
  write pause point leaves no accepted partial artifact; `--resume` records the interrupted attempt `failed`
  (`interrupted`) and continues with the remaining attempts; attempts
  already `ok` are never rerun; if the kit process itself is killed while a child runs, the next start kills nothing
  (the bounded helper ties the child to the parent's job) and records that attempt `interrupted`.
- **FR-015**: Each run MUST record `processes_started` and per-attempt `layers` (`in_process` or `child`); `kit
  overhead --kit FILE --old FILE` reports both paths' counts side by side and the evidence item counts; it fails if the
  kit's attempts, artifacts or checks are fewer than the old runner's.
- **FR-016**: The kit MUST stay Qt-free and network-free; the transport seam has no real network implementation in
  this feature.
- **FR-017**: Tests MUST use planted dev definitions, synthetic briefs and planted child executables only; no paid or
  local model is contacted; nothing reads `out/`, the holdout or the frozen bin-root.
- **FR-018**: Registry ids are reserved for the study arms so later features add operations without changing the
  order generator: the plan supports arms whose operation is any registered id; MG-1109 registers the S, W and
  S-nolock operations, MG-1061/1062 register C (M7) and native A (M8).

### Key Entities

- **Operation descriptor**: id, version, mechanism, route, input/output type names, uses-transport flag.
- **Plan (`mg.kit.plan/1`)**: definition sha256, master seed, order generator id, attempts, plan sha256.
- **Attempt (planned)**: attempt id, brief index, seed, arm id, unit, pair key, arm order index, brief seed.
- **Environment pin (`mg.kit.environment/1`)**: pinned and report-only fields.
- **Run result (`mg.kit.result/1`)**: run status, per-attempt status and code, spy counts, environment comparison,
  process and layer counts.
- **Approved-difference file**: list of `{field, old, new, reason}` rows for the parity check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** (FB-011): for master seed 20261209 and 3 briefs x 8 arms, 3 of 3 recorded orders equal the golden; 2 of
  2 plan runs are byte-identical; a hand-edited plan is refused (1 of 1).
- **SC-002** (R8F29-AC02): real sends are 0 in 4 of 4 no-send modes; `paid` and `local_model` requests are refused
  with 0 operations entered (2 of 2); the open trace lists only the named files.
- **SC-003** (R8F29-AC03): the environment matrix has one case per pinned field (4) refused with the field named and 0
  operations entered, and one case per report-only field (3) allowed and recorded.
- **SC-004** (R8F30-AC01, AC02): 2 of 2 fixed-seed runs match the golden MIDI sha256; the invalid parameter fails;
  the planted k=3 failure leaves attempts 1-2 `ok` and 4-6 run, run status `completed_with_failures`.
- **SC-005** (R8F30-AC03): the timeout case ends `timeout` with no child left and no partial output; the exit-3 case
  ends `child_failed` with exit code 3; both prove a real process ran.
- **SC-006** (R8F30-AC04, AC05): parity passes with the approved file and fails naming the one planted unapproved
  difference; after a kill at the write pause, 0 partial artifacts are accepted and the resume completes.
- **SC-007** (R8F30-AC06): the overhead report lists both paths' process and layer counts; evidence item counts of
  the kit are not fewer than the old runner's.

## Assumptions

- MG-1042 supplies definitions, the catalog reader and `--trace-opens`; MG-1044 adds lineage, integrity, the
  sanitized view and replay on top of this run folder; MG-1078 supplies the authorization record (X06).
- The old entry runner result used for parity and overhead is a checked-in planted copy of one `mg_evidence run`
  result and run-folder listing for an offline dev entry fixture; the old runner is never run against real evidence.
- The order generator is a Fisher-Yates shuffle driven by SplitMix64 seeded with (master seed, brief index); its
  exact definition is in the plan and contract so research can reproduce it.
- No timing is measured (quiet-window rule); overhead is counts only.

## Out of Scope

- Any live provider call, authorization acceptance, budget reservation or key handling (MG-1078, MG-1079, X06).
- The S, W, S-nolock and D operations (MG-1109; D held), C and native A (MG-1061/1062).
- Attempt lineage fields, fidelity checker, sanitized view and replay (MG-1044); paired checks and statistics
  (MG-1045).
- Changing run.cpp, runall.cpp, runner_checks.cpp, freeze.cpp or build_record.cpp (unchanged until X06).
