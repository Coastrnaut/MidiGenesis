# Feature Specification: Unattended evidence pipeline orchestrator

**Feature Branch**: `feat/mg-776-786-evidence-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-786 (R6-076), theme T16 (Autonomous evidence pipeline), Round 6 autonomous evidence pipeline; kind build;
cost offline. Informs paper reasons C20-R3, C20-R4 (inventory.md); moves no claim reason.

## Divergence note

Pre-built before MG-769 (evidence build freeze) under the owner's schedule rule 1 (2026-12-05): MG-769 is the only
predecessor that has not passed. Specify..implement ran and the named tests pass on development fixtures (planted roots
and the slot's Release binaries, never of record). Pass needs the frozen-build run after MG-769: the pipeline dry run
and evidence `.autonomy/evidence/MG-786/pipeline-dry-run.json` on the R6-230 evidence build, in bulk through MG-786
together with the other pre-built experiment features where possible.

## Why

The Round 6 evidence must be produced by one recorded, unattended command rather than by hand-run scripts, so every
result can be traced to how it was produced and no manual step can be skipped or reordered (Sandve et al. 2013,
doi:10.1371/journal.pcbi.1003285: avoid manual steps, record how every result was produced; Peng 2011,
doi:10.1126/science.1213847: reproducibility needs the code and data path, not only the result).

**Who**: experiment runners and agents scripting the studio CLI, and the lead verifying evidence.

## Clarifications

### Session 2026-12-05

- Q: Python or a C++ subcommand? → A: Python with `python -I` over the shipped CLI, like the R6-002 runner; a studio CLI alias may call it later but is not part of this feature.
- Q: How are paid or local-model arms handled? → A: Not in the registry at all: every Round 6 entry is offline, so the pipeline never waits on the owner. A paid or live-local rerun is an optional extension (not part of pass; needs a new owner cap).
- Q: Parallelism? → A: Sequential by default for determinism; `--jobs N` (max 4, the helper-process cap) only across independent entries, with output order fixed by entry id.
- Q: Where does the run id come from? → A: The source commit short hash plus a counter; never a timestamp inside bundle content (timestamps go to the run log).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The registry lists every preregistered entry exactly once (Priority: P1)

The lead runs the pipeline's registry check and learns whether the evidence registry and the preregistered experiment
list agree: every entry of docs/lab/round6/experiments-r6.md appears in the registry exactly once, with the same entry
sha256, cost class and owning feature.

**Why this priority**: an entry missing from the registry would be skipped silently, the first failure the feature must
detect.

**Independent Test**: `governance.r6_pipeline_plan` runs the check on the repository registry and on planted registries
(one entry missing, one listed twice, one with a stale entry sha256, one paid arm added).

**Acceptance Scenarios**:

1. **Given** the committed registry, **When** the registry check runs, **Then** it exits 0 with outcome `complete`,
   listing every preregistered entry exactly once.
2. **Given** a registry missing one preregistered entry or listing one twice, **When** the check runs, **Then** it
   exits 0 with outcome `selfcheck_failed` naming the entry.
3. **Given** a registry entry whose recorded entry sha256 differs from the preregistered text, **When** the pipeline
   runs, **Then** that entry is not run, the summary outcome is `entry_hash_mismatch` and the entry is named.
4. **Given** a registry entry that carries an optional-extension arm (paid or live-local, key `arm` or `arms`) or a
   cost class differing from the preregistered Index, **When** the check runs, **Then** the outcome is
   `selfcheck_failed`: such arms are never part of the registry (an entry whose preregistered cost class is not offline
   is handled by User Story 3).

---

### User Story 2 - One command runs every entry in a deterministic dependency order (Priority: P1)

An agent runs `python -I scripts/experiments/evidence.py run-all --out out/r6-pipeline/<run-id>` and every registered
entry runs through the preregistered experiment runner (R6-002), which reaches the product only through the studio CLI
(R6-061), in an order fixed by the dependencies and the entry ids, never by file-system order.

**Why this priority**: the core behaviour of the feature.

**Independent Test**: `governance.r6_pipeline_order` runs a synthetic three-entry registry (one entry depending on the
other two) on a planted root with the slot's binaries.

**Acceptance Scenarios**:

1. **Given** a three-entry registry where E83 depends on E81 and E82, **When** `run-all` runs, **Then** E81 and E82
   run before E83, each through the runner, the summary on stdout is one JSON document with outcome `complete` and the
   exit code is 0.
2. **Given** the same registry with the entry files listed in another order, **When** `--dry-run` runs twice, **Then**
   the two plans are byte-identical and equal to the committed golden plan.
3. **Given** an entry whose runner refuses or fails, **When** `run-all` runs, **Then** its dependants are recorded
   `blocked_by` that entry, the other entries still run, the exit code is 0 and the outcome is `run_failed`; nothing is
   retried silently.
4. **Given** bad arguments, an unreadable registry or a malformed registry (cycle, unknown dependency, bad JSON),
   **When** the command starts, **Then** it exits 2, 3 or 5 respectively with one diagnostic line and runs nothing.
5. **Given** `--only E83`, **When** `run-all` runs, **Then** only E83 and its dependencies run.

---

### User Story 3 - Entries that need an owner cap or a live local model are recorded, never attempted (Priority: P1)

**Why this priority**: the pipeline must never wait on the owner, spend money or start a model.

**Independent Test**: `governance.r6_pipeline_not_run` runs a planted registry with an entry of cost class `paid` and
one of cost class `live-local` and checks that no process was started for them.

**Acceptance Scenarios**:

1. **Given** an entry whose cost class is not `offline`, **When** `run-all` runs, **Then** it is recorded `not_run` with
   the reason `cost_class_<class>: needs a new owner cap or LM Studio`, no process is started for it and its dependants
   are `blocked_by` it.
2. **Given** a run in which every entry ran or was recorded, **When** the summary is read, **Then** every registered
   entry has exactly one status (`reused`, `ran`, `not_run`, `failed`, `blocked_by` or `entry_hash_mismatch`); none is
   missing.

---

### User Story 4 - A result is not computed twice (Priority: P2)

**Why this priority**: each experiment feature already ran its entry; re-running every entry would double the work,
but reuse must be exact so any drift forces a re-run.

**Independent Test**: `governance.r6_pipeline_reuse` plants committed results with a matching manifest and with a
manifest whose reuse key differs in one field.

**Acceptance Scenarios**:

1. **Given** a committed result whose manifest matches the reuse key, **When** `run-all` runs, **Then** the entry is
   recorded `reused` with the matched key values and no runner process is started for it.
2. **Given** a committed result whose manifest differs in one reuse-key field (for example the scripts sha256),
   **When** `run-all` runs, **Then** the entry is re-run and the differing field is named; the committed result is
   never overwritten.
3. **Given** `--rerun-all`, **When** `run-all` runs, **Then** every entry is re-run regardless of manifests.
4. **Given** `--dry-run`, **When** the plan is printed, **Then** it states for each entry whether it would be reused
   or run and why.

### Edge Cases

- No evidence-build record yet (before MG-769): nothing can be reused (the reuse key has no evidence source commit) and
  the plan says so; `run-all` then needs `--dev-bin` (development runs, never of record) or exits 2.
- A dependency cycle or a dependency on an unknown entry: exit 5 before anything runs.
- An entry the runner refuses (`not_run`, runner exit 7): status `failed` with the runner's reason; outcome
  `run_failed`.
- Two runs into the same `--out` folder: the second exits 3 (output folder not empty), so a
  run never overwrites another run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command, `python -I scripts/experiments/evidence.py run-all`, MUST run every entry of the evidence
  registry through the R6-002 runner, which reaches the product only through the studio CLI with JSON in and out.
- **FR-002**: The registry MUST list every entry of docs/lab/round6/experiments-r6.md exactly once with its entry
  sha256, cost class, owning feature, runner invocation, studio CLI steps, inputs, outputs and dependencies; the
  registry check MUST report a missing, duplicated, extra or stale entry as `selfcheck_failed`.
- **FR-003**: The run order MUST be a topological order of the dependencies with ties broken by entry id, independent
  of file-system and registry order; `--dry-run` MUST print the plan as JSON, byte-identical across invocations.
- **FR-004**: An entry whose cost class is not `offline` MUST be recorded `not_run` with its reason and never attempted;
  optional-extension arms (paid or live-local) MUST NOT appear in the registry.
- **FR-005**: An entry with a committed result whose manifest matches the reuse key (entry sha256, evidence source
  commit, preset, compiler full version, seeds, fixture-set hash, the commit of the driving tree, the sha256 of
  scripts/experiments/** and the runner version; never binary sha256) MUST be recorded `reused` with the matched
  values; any other entry MUST be re-run; `--rerun-all` MUST force every entry; a committed result MUST never be
  overwritten.
- **FR-006**: A failed entry MUST keep its attempt log and exit code; its dependants MUST be `blocked_by` it; the other
  entries MUST still run; nothing is retried silently.
- **FR-007**: Exit codes MUST be the R6-061 classes only: 0 (the command did its job; the verdict is in the summary's
  `outcome`: `complete`, `run_failed`, `entry_hash_mismatch` or `selfcheck_failed`), 2 usage, 3 io, 5 validation
  (malformed registry). No new exit code. When several verdicts apply, `selfcheck_failed` (nothing runs) wins over
  `entry_hash_mismatch`, which wins over `run_failed`, which wins over `complete`.
- **FR-008**: The run id MUST be the driving commit's short hash plus a counter; no timestamp inside summary content
  that is compared (timestamps go to the run log only).
- **FR-009**: `--only E-NN` MUST run one entry and its dependencies; `--jobs N` (at most 4) MAY run independent entries
  in parallel with output order fixed by entry id; sequential is the default.
- **FR-010**: Every song an entry produces MUST stay kept by the runner under out/experiments/E-NN/<run>/songs with
  its index.csv; the pipeline summary MUST list each entry's songs folder and index sha256 (never the MIDI bytes).
- **FR-012**: The plan, summary and run log MUST hold no credential, no home-directory path (paths relative to the
  root) and no prompt or reply text; they record ids, statuses, exit codes and sha256 values only.
- **FR-011**: The pipeline MUST be offline: zero outbound connections, 0 USD, no provider; mg_core is untouched and
  stays Qt-free.

### Key Entities

- **Registry entry**: id, feature, cost class, entry sha256, runner args, studio steps, inputs, outputs, depends_on.
- **Plan**: ordered entries with the decision per entry (`run`, `reuse`, `not_run`, `blocked`) and the reason.
- **Summary**: run id, outcome, per-entry status, runner exit code, result outcome, manifest path and sha256, songs.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of preregistered entries appear exactly once in the registry (42 of 42 at the time of writing).
- **SC-002**: Two dry-run plans of the same inputs are byte-identical (2 of 2 invocations).
- **SC-003**: 0 processes are started for an entry whose cost class is not offline.
- **SC-004**: An entry with a matching manifest starts 0 runner processes; an entry with one differing key field is
  re-run in 100% of planted cases.
- **SC-005**: The four named tests `governance.r6_pipeline_plan`, `governance.r6_pipeline_order`,
  `governance.r6_pipeline_not_run` and `governance.r6_pipeline_reuse` pass.

## Assumptions

- Every Round 6 entry is cost class offline today; non-offline handling exists for planted registries and future
  entries.
- Dependencies are curated in the registry with a reason: E26 depends on every other entry, E39 on every contrast
  entry, E63 on E57.
- Before MG-769 the pipeline runs dry or development runs only; runs of record need the evidence build.
