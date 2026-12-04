# Feature Specification: RP-169 CLI scriptability of the Round 6 experiments

**Feature Branch**: research/paper (no new branch)
**Feature directory**: specs/rp-169-cli-scriptability
**Created**: 2026-12-03
**Status**: Draft
**Input**: Research ledger feature RP-169. The owner wants every Round 6 experiment run by a Claude desktop app session that writes scripts against a studio CLI. Inventory the command lines that exist (pinned build 6e97dd06 and origin/main), break each of the 42 preregistered experiments into its steps, mark each step exists-at-pin / main-only / missing, and consolidate the gaps into a minimal studio CLI contract mapped to Round 6 feature ids. Research-only: no product code, no MG ids, no provider calls.

## Clarifications

### Session 2026-12-03

Answered by the research agent with documented defaults (no owner questions needed; all choices reversible).

- Q: Does a step served by a legacy command (`midigenesis` or the pre-studio `midigenesis_ws` verbs) count as exists-at-pin when the preregistration requires the studio CLI? → A: Yes, it is exists-at-pin, with the extra column `studio form` = no; the counts are reported both ways (any CLI, studio form).
- Q: How many rows does an experiment get when one step kind needs several capabilities? → A: One row per (experiment, step kind); the row lists every capability it needs and takes the worst status (missing < main-only < exists-at-pin).
- Q: When is a missing step "covered" by a Round 6 feature? → A: When a feature's prompts.md block names the command (or, for runner-side steps, the feature is R6-002, R6-127 or R6-220 by title); otherwise it is `uncovered`.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See which experiment steps can be scripted today (Priority: P1)

The engineering lead wants, for each of the 42 Round 6 experiments, the list of its steps and whether each step can be scripted now on the pinned build, only on current main, or not at all, so the lead knows how far the studio CLI work (R6-061..072) is from letting a desktop session run the experiments.

**Why this priority**: Every Round 6 experiment must run through the studio CLI; a step nobody can script blocks the experiment.

**Independent Test**: Open docs/lab/eng-support/cli-scriptability.md and find one row per (experiment, step) with a status, the command tried and its exit code where the status is exists-at-pin, a JSON flag and an exit-code-documented flag.

**Acceptance Scenarios**:

1. **Given** the step matrix, **When** the reader looks up E07, **Then** the export, re-import, reproduce and compare steps each carry one of the three statuses, and every exists-at-pin step names the command and the exit code recorded by the probe.
2. **Given** the probe record out/eng-support/rp169/probe.json, **When** the reader re-runs the probe script, **Then** the same commands give the same exit codes.

### User Story 2 - A minimal CLI contract for the gaps (Priority: P1)

The engineering lead wants the missing pieces consolidated into one minimal contract (command syntax, JSON output fields, exit codes, determinism flags), each mapped to the Round 6 feature that should provide it.

**Why this priority**: The contract is what engineering acts on; without the mapping the gaps cannot be scheduled.

**Independent Test**: The report has a contract table where every missing step of the matrix points to a contract row, and every contract row names an R6 feature id or the marker `uncovered`.

**Acceptance Scenarios**:

1. **Given** a missing step, **When** the reader follows its contract row, **Then** the row gives syntax, JSON fields, exit codes, determinism flags and the covering R6 feature id (or `uncovered`).

### User Story 3 - Gaps no Round 6 feature covers (Priority: P2)

The lead wants a short list of experiment steps that no Round 6 feature provides, ranked by how many experiments they block.

**Independent Test**: The report has an "uncovered gaps" section listing each gap with the experiments it blocks and a proposed owner feature.

**Acceptance Scenarios**:

1. **Given** the uncovered list, **When** the reader checks one gap, **Then** the prompts.md text of the R6 features searched does not name a command providing it.

### Edge Cases

- A step served by a non-studio command (legacy `midigenesis`, `midigenesis_ws`) counts as exists-at-pin only if the probe ran it with exit 0 on the pinned binaries; whether it satisfies the R6 requirement "through the studio CLI" is noted separately.
- `midigenesis_ws.exe` needs the Qt runtime on PATH; the probe adds the Qt bin directory and records it.
- A step that is pure analysis in the R6-002 runner (statistics, Holm, result JSON writing) is classed as runner-side, not CLI, and mapped to R6-002/R6-127.
- A command that exists on main only cannot be executed (no build of main is made); its status rests on source reading and names the source file.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The study MUST run every probed command on the pinned binaries (build/windows-msvc/Release, build 6e97dd06) offline, on temp files under out/eng-support/rp169/, and record argv, exit code and whether stdout is one JSON document in out/eng-support/rp169/probe.json.
- **FR-002**: The study MUST read the command-line source on origin/main (src/cli, src/cli_ws, src/workspace/commands.cpp) and list the commands added after the pin.
- **FR-003**: The study MUST cover all 42 experiments of docs/lab/round6/experiments-r6.md, each broken into steps from the fixed step vocabulary (load, generate, mgl, replay, metrics, instrument, export, compare, record), and give each step exactly one status: exists-at-pin, main-only, or missing; one row per (experiment, step kind), worst status of the capabilities it needs, plus a `studio form` column (yes/no) and the class `runner` for steps the R6-002 runner does itself.
- **FR-004**: Each exists-at-pin step MUST name the probe step (command) and its exit code; each step MUST state JSON output (yes/no) and exit codes documented (yes/no, with the document); documents that count: the command's own `--help`/usage text, docs/guides/troubleshooting.md (legacy `midigenesis` codes) and docs/guides/workspace-cli.md (`midigenesis_ws` codes).
- **FR-005**: The study MUST consolidate missing and main-only steps into a minimal contract table (syntax, JSON fields, exit codes, determinism flags) and map each row to the Round 6 feature id(s) whose prompts.md block names that command, or mark it `uncovered` (runner-side steps are covered by R6-002, R6-127 or R6-220 by title).
- **FR-006**: The report MUST give counts of steps per status (for any CLI and for the studio form) and list the uncovered gaps ranked by experiments blocked.
- **FR-007**: The study MUST make no provider call or network connection, pass no provider flag, read no credential or key file (claude-api.txt, openalex_key), and change no product file (src/, CMake, presets, tests, scripts/).
- **FR-008**: Helper scripts MUST live under docs/lab/eng-support/tools/rp169_*.py and run with `python -I`.

### Key Entities

- **Probe step**: name, argv, exit code, stdout-is-JSON, first output line.
- **Experiment step**: experiment id, step kind, needed capability, status, evidence (probe step or main source file), JSON flag, exit-codes-documented flag, contract row.
- **Contract row**: command syntax, JSON fields, exit codes, determinism flags, covering R6 feature ids or `uncovered`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 42 of 42 experiments appear in the step matrix, each with at least 3 steps.
- **SC-002**: 100% of exists-at-pin capabilities cite a probe step whose recorded exit code equals the expected one (0, except refusal probes that expect the documented refusal code, such as 7 for a stale base).
- **SC-003**: 100% of missing or main-only steps map to a contract row; every contract row names R6 ids or `uncovered`.
- **SC-004**: The report states the three status counts and the uncovered gap list, and stays readable in one sitting (the summary under 500 words, tables after it).
- **SC-005**: Re-running the probe gives identical exit codes for every step.

## Assumptions

- The pinned binaries in this worktree are build 6e97dd06 as stated by the lead; the probe records their version line.
- "Through the studio CLI" in the preregistration means the `studio` command family of R6-061 (`midigenesis_ws studio ...` and `midigenesis_studio_core`); legacy commands that do the same work are reported as exists-at-pin with a note that the runner contract still needs the studio form.
- Runner-side analysis (statistics, Holm, manifest, result JSON) belongs to R6-002/R6-127 and is not a CLI gap; it is classed `runner`.
- Ownership of a command by a feature is read from prompts.md: a feature owns a command when its block names it.
