# Feature Specification: Studio CLI entry point for the bounded revision loop

**Feature Branch**: `feat/g-runs-export`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2720. Rule-8 extension of the passed MG-767 studio `auto` CLI group. Source R8-447, R-IDEA-7373:res2: 'The revision loop has a product entry point.' The bounded located-revision loop of MG-682 (located repair and resample arms at a matched evaluation budget, span-hash leak refusal, MG-674 brief re-check) is today reachable only from tests. Add a product entry point to the studio auto group: `studio auto revise` that runs one arm on a plan against one located constraint on a new draft branch (auto/revise-N), records the arm record, never promotes and never contacts a provider (offline engines only). AC-1: the revision loop has a product entry point; test backlog.r8_447.ac01 fails when the entry point is planted out (MG-767 behaviour reverted to its passed state). AC-2: the no-promote check covers the entire studio auto command and exit matrix by direct verification (every command and every documented exit class run, main unchanged, no promote record), not only a located test."

**Ledger scope**: Rule-8 addition to the passed MG-767 (a change to a passed feature gets a new id). Source R8-447; source units: R-IDEA-7373:res2. Acceptance: AC-1 the revision loop has a product entry point, test `backlog.r8_447.ac01` (fails when MG-767 behaviour is reverted to its passed state); AC-2 no-promote test located, the entire command/exit matrix needs direct verification (`backlog.r8_447.ac02`). Predecessor: MG-767 (pass). Started under owner decision 323.

## Clarifications

### Session 2026-12-21

- Q: Why a new `auto revise` command instead of a located-constraint flag on `auto run`? → A: The research ask (R-IDEA-7373) is the MG-682 bounded revision itself (matched evaluation budget, span-hash leak refusal, brief re-check, per-round record); `auto run` drives the different MG-760 loop, and leaving it untouched keeps every existing `auto run` output byte-identical (reversible lead decision, autonomous run).
- Q: Which exit code does a run get when the span cannot be regenerated or no round is accepted? → A: Exit 0; the verdict is in the result (`record.refused` = `not_located:<code>`, `improved` false), as `auto run` reports stop outcomes with exit 0 (FR-006).
- Q: Do `auto status`, `log`, `curve` and `faults` read revise runs? → A: No; they stay song-run commands. The revise result is the record, and its sha256 in the committed version's reason ties it to the branch (FR-004).
- Q: Which rounds default and limit? → A: Default 4, range 1..8 (the MG-682 `kMaxArmRounds`), else exit 2 `studio.usage.rounds` (FR-002).
- Q: (Implement, 2026-12-21, reversible lead decision) Which codes do the arm's `revision.*` errors and the schema-checked flags get? → A: The arm's errors are passed through as `studio.validation.revision_<code>` (exit 5) so the shared studio code table needs no new family; flags the catalog schema already checks (missing `--arm`, `--plan` or `--constraint`, an arm outside the enum, `--rounds` above 8) are refused by the framework as `studio.usage.params` (exit 2) before the handler runs (FR-006).
- Q: Does the matrix test count the Qt-free host refusal as a case of exit class 7? → A: Yes, plus one `ws`/`orch` refusal (stop then continue, `orch.auto.limit`); classes 8 and 10 are documented as never occurring and are asserted absent from the group's declared exits instead of run (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Revise a song against one located constraint from the CLI (Priority: P1)

A person or agent has a song plan whose realisation breaks one located rule (for example "the bass in bars 3-4 stays at or below pitch 50"). They call `midigenesis_ws studio auto revise` with the project, the plan, the constraint and the arm (located repair or resample). The command runs the bounded revision loop of MG-682 offline, at a fixed number of evaluation rounds, and stores the best accepted song on a new draft branch `auto/revise-N`. The answer is one `mg.studio.cli/1` envelope with the run number, the arm, the branch, the revision, the initial and final constraint distance, the rounds, and the full arm record (every round's seed, distance, acceptance and refusal, the span hashes for located repair, the curve).

**Why this priority**: This is the product entry point the research asked for (R-IDEA-7373:res2); without it the bounded revision loop exists only inside tests.

**Independent Test**: Import a fixture song into a project, run `studio auto revise` with a located constraint for each arm, and check the envelope, the draft branch, main unchanged and that rerunning on a fresh copy gives the same result.

**Acceptance Scenarios**:

1. **Given** a project and a plan whose bars 1-2 of one track break a `max_pitch` constraint, **When** `studio auto revise --arm located-repair --rounds 4 --json` runs, **Then** it exits 0, `result.branch` is `auto/revise-1`, a draft branch, `result.record.arm` is `located_repair`, `result.record.rounds` has 4 entries, every accepted round has equal span hashes before and after, and main's head is unchanged.
2. **Given** the same inputs, **When** `--arm resample` runs, **Then** it exits 0 on `auto/revise-2` with `result.record.arm` `resample` and the same budget and number of evaluations as the located repair run.
3. **Given** a fresh copy of the same project and inputs, **When** the same command runs again, **Then** the result envelope is byte-identical (same `--clock` and seed base; the result holds no path).
4. **Given** a brief targets file, **When** `--brief` is given, **Then** every round carries the MG-674 brief re-check and a round that breaks the brief is refused (`recheck_broken`), never accepted.

---

### User Story 2 - The whole studio auto group never promotes, verified command by command (Priority: P2)

A reviewer needs proof that no `studio auto` command and no documented exit path can promote a draft to main, by running every command of the group (run with each arm, continue, status, log, curve, faults, stop, album, album-status, revise) and at least one case of every documented exit class, and checking after each that main's head is unchanged and main's history holds no promote record.

**Why this priority**: AC-2: MG-767's no-promote test was located, but it did not run every command and every exit class directly.

**Independent Test**: One scripted test walks the matrix and asserts the main head and history after every call.

**Acceptance Scenarios**:

1. **Given** a project, **When** each command of the group runs once on its success path and once per documented exit class it can return, **Then** each exit code is the documented one and main's head after the call equals main's head before the whole matrix.
2. **Given** the matrix has run, **When** main's history is searched, **Then** it holds no promote record.
3. **Given** a command of the group is added to the registry but missing from the matrix, **When** the test runs, **Then** it fails naming the command (the matrix is compared with the group's registered command list).

### Edge Cases

- A constraint file that is not JSON or has a missing, unknown or wrongly typed field: exit 4 `studio.parse.constraint`, no branch.
- A well-formed constraint that names a track the song does not have, bars outside the plan, an unknown kind or a bad bound: refused before anything is written (exit 5, `studio.validation.revision_bad_constraint`), no branch is made.
- A plan that does not compile at seed 1: exit 5 `studio.validation.revision_initial`, no branch.
- `--rounds` outside 1..8: exit 2 (`studio.usage.params` from the catalog schema, `studio.usage.rounds` from the handler).
- An unknown arm: exit 2 (`studio.usage.params`).
- No round accepted (every round refused or no better): the branch still holds the initial realisation, `result.improved` is false; exit 0 (the verdict is in the result, as for `auto run`).
- The located span cannot be regenerated (for example a locked track): the arm-level refusal `not_located:<code>` is reported with exit 0 and the initial realisation on the branch, `rounds` empty.
- The Qt-free core host: refuses the command with exit 7 `studio.host.no_persistent_store`, like the rest of the group.
- A provider flag: the command has none and contacts no provider; an unknown flag is exit 2.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio `auto` group MUST offer `revise` (`midigenesis_ws studio auto revise --project P --plan FILE --constraint FILE --arm located-repair|resample [--rounds N] [--seed-base N] [--brief FILE] --json`), listed in the group's command table with its parameter and output schemas.
- **FR-002**: `revise` MUST run the MG-682 bounded revision arm on the plan and constraint with the given rounds (default 4, range 1..8) as the matched evaluation budget, offline engines only, and contact no provider.
- **FR-003**: `revise` MUST create a new draft branch `auto/revise-N` from main (N one more than the highest existing revise run) and commit to it exactly one version: the best accepted song, or the initial realisation when no round was accepted.
- **FR-004**: The result MUST hold `run`, `arm`, `branch`, `revision`, `initial_distance`, `final_distance`, `satisfied`, `improved`, `evaluations`, `budget`, `cost_micros` (0) and `record` (the MG-682 arm record JSON), and the committed version's reason MUST name the run, the arm and the sha256 of the record JSON so the record can be checked against the branch.
- **FR-005**: Every input check (flags, files, constraint JSON, plan text, constraint against the plan) MUST happen before anything is written; a refused call MUST leave no branch.
- **FR-006**: Exit codes MUST be the R6-061 classes in the group's documented table: 2 `studio.usage.*`, 3 `studio.io.*`, 4 `studio.parse.*` (constraint or brief file not JSON, a missing, unknown or wrongly typed constraint field, MGL parse errors), 5 `studio.validation.revision_*` (a well-formed constraint whose kind, bars, bound or track do not fit the plan or song; the plan not compiling at seed 1; options), 7 host refusal and `ws.*` refusals.
- **FR-007**: No `studio auto` command or flag, `revise` included, MUST promote or write to main.
- **FR-008**: The same inputs, `--clock` and seed base on a fresh copy of the project MUST give a byte-identical result envelope.
- **FR-009**: A test (`backlog.r8_447.ac01`) MUST run `revise` for both arms and fail when the command is absent (MG-767 behaviour reverted to its passed state).
- **FR-010**: A test (`backlog.r8_447.ac02`) MUST run every command of the `studio auto` group on its success path and one case per documented exit class (0, 2, 3, 4, 5, 7, 9; 8 and 10 never occur and MUST be absent from every command's declared exits), assert the exit code and that main's head and history are unchanged after each, and fail when the group's registered command list holds a command the matrix does not run.
- **FR-012**: Existing outputs MUST stay byte-identical: every `auto run`, `auto album` and inspection result and the MG-682 arm record JSON (the kept best song is not serialised).
- **FR-011**: The handler MUST only parse, call the public mg_core revision API and serialise; mg_core gains no dependency on the CLI layer and stays Qt-free (governance.r6_auto_dependency_direction keeps passing).

### Key Entities

- **Revise run**: one call of `auto revise`; number N, draft branch `auto/revise-N`, one committed version.
- **Located constraint**: track, bar range, kind (`max_pitch`, `min_pitch`, `note_count`) and bound or range (the MG-682 contract).
- **Arm record**: the MG-682 `midigenesis.r6.revision_arm.v1` record: arm, budget, rounds, evaluations, distances, curve, per-round seeds, refusals and span hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both arms run from the CLI on a fixture song and exit 0 with schema-valid results; the located repair run's accepted rounds all keep the span hash (0 span leaks accepted).
- **SC-002**: Planting the command out (MG-767 as passed) makes `backlog.r8_447.ac01` fail.
- **SC-003**: 100% of the group's registered commands and 100% of its documented exit classes are run by `backlog.r8_447.ac02`; main's head is unchanged after every one of them and main's history has 0 promote records.
- **SC-004**: Two runs on fresh copies give identical result envelopes (2 of 2).
- **SC-005**: 0 outbound connections and 0 USD (no provider path in the command).

## Assumptions

- The constraint is given as a JSON file (the MG-682 contract's shape: `track`, `from_bar`, `to_bar`, `kind`, `bound` or `lo`/`hi`); inline JSON is out of scope.
- The plan is an MGL file, as for `auto run --plan`; the project's current song is not re-derived into a plan.
- Revise runs are numbered separately from song runs (`auto/run-N`) and album runs (`auto-album/run-N`); `auto status/log/curve/faults` stay song-run commands, and the revise result itself is the record (no separate revise-status command).
- Mock providers only in tests; nothing here makes a live call.
