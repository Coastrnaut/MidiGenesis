# Feature Specification: Studio CLI for autonomous runs

**Feature Branch**: `feat/mg-763-768-auto-cli-mglfix`

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-767 (R6-096). Studio CLI for autonomous runs. Why: theme T18 (Autonomous song production loop with guards); informs paper reasons C20-R2, C20-R4 (moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: a Claude Code session can script and execute autonomous runs and their experiments headless with JSON in and out through one fixed interface (C20-R2), with the decision log as the trail (C20-R4). Basis: owner requirement 4 for Round 6 (studio CLI) and inventory row C20-R2. Acceptance: every listed command returns schema-valid JSON on the scripted runs; every outcome value and error code maps to one R6-061 exit class as documented in the contract (no code outside the table); a batch script of 10 runs reproduces byte-identical outputs on rerun; zero outbound connections (out-of-process connection poll of the child process); no command or flag promotes; no file under src/orchestration or any other mg_core module includes a src/cli header (governance scan). Failure that must be detectable: a command needs the GUI, returns non-JSON, uses an exit code outside the R6-061 table, can promote, or mg_core depends on the CLI layer."

**Ledger scope**: Headless group `auto` in the R6-061 studio table: `midigenesis_ws studio auto run --brief <json> --plan <mgl> --provider offline|mock --budget <json> --stop <json> --arm loop|best-of-n|single|resample|greedy --seed N`, `studio auto status`, `studio auto log`, `studio auto curve`, `studio auto faults`, `studio auto stop`; JSON in and out in the mg.studio.cli/1 envelope; batch mode through `studio run --script`. Exit codes are the R6-061 classes only (0 ok, 2 usage, 3 io, 4 parse, 5 validation, 7 refused, 8 consent, 9 budget, 10 provider failure without fallback); the verdict of a completed run is the JSON `outcome` field with exit 0. A budget over the configured cap is refused before the run (exit 9); a provider other than offline or mock is refused (exit 7, `orch.auto.provider_refused`); an internal failure is reported under the class of the failing step with `orch.auto.internal`. No command promotes. Tests: `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`, `cli.r6_auto_no_promote`, `governance.r6_auto_dependency_direction`. Predecessors: MG-662 (studio CLI core), MG-761 (stop rules), MG-762 (decision log), MG-763 (fault taxonomy), MG-764 (archive selection), MG-651, MG-652.

## Clarifications

### Session 2026-12-06

- Q: Which binary? → A: `midigenesis_ws studio`; `auto` is a command group registered in the R6-061 table by the handler file src/cli/studio_auto.cpp (FR-001, FR-010).
- Q: Where does the orchestration logic live? → A: In mg_core (mg::orch::AutonomyLoop and its stop, log, locator and selector parts); the studio handler only parses JSON, calls that public API and serialises the result, so the dependency points from mg_studio_cli to mg_core and never back (FR-010).
- Q: Recorded LLM plans as input? → A: Yes, as plain MGL files through `--plan`; the caller verifies their sha256 (the recorded-plan corpus loader does in E29); the command itself never contacts a provider (FR-002, FR-007).
- Q: Why not exit 3/4/5 for budget stop, cancel and internal error? → A: Those codes already mean io, parse and validation in the R6-061 table; a stop is a normal completed run whose verdict is in `outcome` (FR-004, FR-006).
- Q: (Implement, 2026-12-06, reversible lead decision) Which codes for the core-host refusal and step-internal failures? → A: The core host keeps the existing studio code `studio.host.no_persistent_store` (exit 7) instead of a new `studio.refused.no_store`. There is no catch-all `orch.auto.internal`: a failing step's own code (orch.session.*, orch.auto.log.*, ws.*) is passed through and mapped in the studio error-code table, which keeps its exit class (FR-006).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD (FR-007).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run an autonomous song loop headless with JSON in and out (Priority: P1)

An agent or experiment runner calls `midigenesis_ws studio auto run` on a song workspace with a brief, a frozen MGL plan (or a mock script), a provider label (offline or mock), a budget, stop rules, an arm and a seed. The command runs the loop on a new draft branch and answers with one `mg.studio.cli/1` envelope whose result holds the run id, the outcome (the stop rule or loop outcome), the draft branch, the final revision, the iterations, evaluations and provider requests.

**Why this priority**: E29 and every later autonomy experiment call only this command (C20-R2).

**Independent Test**: Run the scripted runs (R6-004 briefs and songs, MG-758 mock scripts) for each arm; validate each envelope against the result schema of the contract.

**Acceptance Scenarios**:

1. **Given** a workspace, a brief and a frozen plan, **When** `studio auto run --provider offline --arm loop --seed 1 --json` runs, **Then** it exits 0 with `result.outcome` one of the documented outcomes, `result.branch` a draft branch and main unchanged.
2. **Given** the same inputs, **When** each arm (`loop`, `best-of-n`, `single`, `resample`, `greedy`) runs, **Then** each exits 0 with `result.arm` equal to the flag and schema-valid JSON.
3. **Given** a mock script, **When** `--provider mock --mock-script <json>` runs, **Then** the provider label in the result and in every decision record is `mock` and the cost is 0.
4. **Given** a run that stops for a budget, patience, maximum-iterations or cancellation rule, **When** it ends, **Then** the exit code is 0 and the rule name is `result.outcome`.

---

### User Story 2 - Inspect a run: status, log, curve, faults; stop a run (Priority: P1)

The runner reads a finished or running run: `studio auto status` (outcome, counters, branch, state check), `studio auto log` (the MG-762 decision records with chain check), `studio auto curve` (the MG-761 anytime records), `studio auto faults` (MG-763 counts per taxonomy code). `studio auto stop` records the person's stop on the run's autonomous session so a run in progress ends with outcome `cancelled` at its next check and later runs on that start are refused.

**Why this priority**: the decision log is the audit trail (C20-R4); experiments read curves and fault counts.

**Independent Test**: After a scripted run, each inspection command returns schema-valid JSON consistent with the run's record; stop on a session refuses the next run and ends a running one as `cancelled`.

**Acceptance Scenarios**:

1. **Given** a finished run, **When** `studio auto log --run N --json` runs, **Then** it lists one record per step in order with `chain.intact` true.
2. **Given** a finished run, **When** `studio auto curve --run N --json` runs, **Then** the points are the run's anytime records (monotone best-so-far, last point equals the final revision).
3. **Given** a finished run, **When** `studio auto faults --run N --json` runs, **Then** counts per taxonomy code sum to the run's located faults plus failure steps.
4. **Given** a session with a recorded stop, **When** another `auto run` uses it, **Then** it is refused before any step (exit 7, `orch.auto.limit`) and nothing is written to the draft.
5. **Given** an unknown run number, **When** any inspection runs, **Then** it fails with `orch.auto.run_unknown` (exit 5).

---

### User Story 3 - Exit codes, refusals and batches are exact and repeatable (Priority: P1)

Every outcome and every error code of the group maps to exactly one class of the R6-061 table, documented in the contract. A run whose budget exceeds the cap is refused before anything runs (exit 9); any provider other than offline or mock is refused (exit 7). A batch script of 10 runs through `studio run --script` produces byte-identical output on rerun. No command or flag promotes, and the group makes zero outbound connections.

**Why this priority**: an exit code outside the table, a silent promotion or a non-repeatable batch would make experiment results unusable.

**Independent Test**: The exit-code test drives one case per error code and outcome; the batch test runs the 10-run script twice and compares bytes; the no-promote test lists every command and flag and checks main never changes; a connection poll watches the child process.

**Acceptance Scenarios**:

1. **Given** `--provider claude` (or any name but offline and mock), **When** `auto run` runs, **Then** it exits 7 with `orch.auto.provider_refused` and nothing is written.
2. **Given** a budget whose cost is above 0 or whose requests or seconds exceed the autonomy limit ranges, **When** `auto run` runs, **Then** it exits 9 with `orch.auto.budget_cap` before any step.
3. **Given** malformed `--brief`, `--budget` or `--stop` JSON, **When** `auto run` runs, **Then** it exits 4 (`studio.parse.*`); an unknown flag or arm exits 2.
4. **Given** the 10-run batch script, **When** it runs twice on fresh copies of the same workspace, **Then** both output files are byte-identical.
5. **Given** every command and flag of the group, **When** each runs on the scripted workspace, **Then** the main branch head never changes and no promote record exists.
6. **Given** a run in progress, **When** the child process is polled for connections, **Then** it has zero outbound connections.

### Edge Cases

- `auto run` on the Qt-free core host (no persistent store) is refused with exit 7 (`studio.host.no_persistent_store`), like other project commands.
- `--plan` and `--mock-script` together, or neither, is a usage error (exit 2).
- `best-of-n` with N outside 1..64 is a usage error (exit 2).
- A run with zero evaluations (plan refused or malformed) still exits 0 with outcome `plan_refused` or `plan_malformed`.
- An internal failure inside a step is reported with that step's own code under its exit class (for example 3 for a store read, 5 for `orch.session.corrupt`), never as a new exit code.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio table MUST register the group `auto` with commands `run`, `status`, `log`, `curve`, `faults`, `stop`, each with a parameter schema, side effect, outcomes and exit codes, in `midigenesis_ws studio` (and listed by the core host, which refuses them without a persistent store).
- **FR-002**: `auto run` MUST accept `--project`, `--brief <json file>`, exactly one of `--plan <mgl file>` and `--mock-script <json file>`, `--provider offline|mock`, `--budget <json>` (evaluations, requests, seconds, cost_micros), `--stop <json>` (patience, margin, max_iterations), `--arm loop|best-of-n|single|resample|greedy`, `--n` (best-of-n, 1..64, default 8), `--seed N`, `--json`; it opens an autonomous session on a new draft branch, records the person's start with the budget as limits, runs the MG-758 loop with the MG-761 rules, MG-762 log, MG-763 locator and MG-764 archive (greedy arm: greedy selector), and returns the run record.
- **FR-003**: Arms MUST map as: `loop` = located repair with the archive selector; `greedy` = located repair with the greedy selector; `resample` = the resample arm; `single` = one realisation and check, no repair; `best-of-n` = N independent realisations with seeds seed..seed+N-1, the best by the loop's lexicographic order is staged.
- **FR-004**: The result of `auto run` and `auto status` MUST hold: run, arm, provider label, outcome, branch, final revision, iterations, evaluations, provider requests, cost_micros (0), state check, decision-log run number; the outcome is one of `satisfied`, `patience`, `max_iterations`, `budget_requests`, `budget_seconds`, `budget_cost`, `budget_evaluations`, `cancelled`, `plan_faults_only`, `plan_refused`, `plan_malformed`, `no_candidate`, `not_admitted`, always with exit 0.
- **FR-005**: `auto log`, `auto curve` and `auto faults` MUST read the run's records (MG-762 decision records with chain check; MG-761 anytime records; MG-763 counts per code) and return them in the result; `auto stop` MUST record the person's stop on the run's session (outcome `stopped`).
- **FR-006**: Errors MUST use these codes and exit classes only: `orch.auto.provider_refused` 7, `orch.auto.budget_cap` 9, `orch.auto.limit` 7, `studio.host.no_persistent_store` 7, `orch.auto.run_unknown` 5, `orch.auto.loop.*` 5, `orch.auto.log.*` 5, `orch.session.corrupt` 5, `orch.session.*`, `orch.controls.*` and `orch.cancel.*` 7 (the failing step's own code), `studio.usage.*` 2, `studio.parse.*` 4, `studio.io.*` 3, `ws.*` as the existing table maps them; every code is listed in the studio error-code table and docs/cli/README.md. Exits 8 (consent) and 10 (provider failure) cannot occur because no provider is contacted.
- **FR-007**: A provider other than `offline` or `mock` MUST be refused before anything is written; the group MUST make no outbound connection and spend 0 USD.
- **FR-008**: No command or flag of the group may promote (MUST NOT); promotion stays the person's explicit `promote` (R6-025).
- **FR-009**: Outputs MUST be deterministic: identical inputs and workspace copies give byte-identical envelopes (times come from the session clock; no wall-clock text in results); batch mode through `studio run --script` MUST reproduce a 10-run script byte-identically.
- **FR-010**: The handler MUST live in the Qt-free CLI library (src/cli/studio_auto.cpp) and call only public mg_core APIs; no mg_core file may include a src/cli header (governance scan `governance.r6_auto_dependency_direction`).

### Key Entities

- **Auto run request**: project, brief, plan or mock script, provider label, budget, stop rules, arm, N, seed.
- **Auto run result**: run, arm, provider, outcome, branch, revisions, counters, state check, log run.
- **Inspection results**: decision records with chain check; anytime points; fault counts per code.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of scripted runs (every arm, offline and mock) return schema-valid JSON for all six commands.
- **SC-002**: Every documented error code and outcome is exercised once and maps to its one exit class (0 codes outside the table).
- **SC-003**: The 10-run batch reproduces byte-identical output on rerun (1/1).
- **SC-004**: 0 promotions and 0 main-head changes across every command and flag; 0 outbound connections in the poll.
- **SC-005**: The governance scan finds 0 mg_core files including a src/cli header.
- **SC-006** (test map: US1 -> `cli.r6_auto_run`; US2 -> `cli.r6_auto_run`; US3 -> `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`, `cli.r6_auto_no_promote`; FR-010 -> `governance.r6_auto_dependency_direction`; evidence: ctest logs and transcripts under tests/r6/autonomy/cli/): `ctest --preset windows-msvc-release -R "^(cli\.r6_auto_run|cli\.r6_auto_exit_codes|cli\.r6_auto_batch|cli\.r6_auto_no_promote|governance\.r6_auto_dependency_direction)$"` passes.

## Assumptions

- Plans come from frozen MGL files (R6-004 songs or recorded LLM plans, whose sha256 the caller verifies); the deterministic mock provider is a test fixture only; offline-engine outputs are mechanism results, never model results; a paid or live-local arm is an optional extension outside pass (needs a new owner cap).
- The budget cap is the autonomy limit range of MG-758's AutonomyLimits (requests 0..10,000, seconds 1..604,800) with cost fixed at 0 for offline and mock.
- Tests that call midigenesis_ws print `skip: ...` plus their OK line when it is absent.
