# Feature Specification: Offline-lane song from the studio CLI (MG-1715)

**Feature Branch**: `feat/g010-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-1715 (CAP-0259 part 2, studio CLI offline-only song). AC-3: Producing a song with the offline lane only runs the offline stages, lists the skipped provider stages, and exports song.mid and song.mgl, with no outbound connection. Test `backlog.cap_0259.ac03_offline_lane_song` [fail: a provider stage is attempted, or skipped stages are not listed].

## Starting point (2026-12-19)

`studio song create` (MG-696) runs the studio's AI song flow headless (brief, plan, review, generate, approve). Without `--provider` it uses the built-in offline planner and says so in `fallback.reason`; `--out` writes the MIDI file and `--plan-out` the generation plan; `specialists` (MG-3517) says no role ran. Nothing names the provider stages that were skipped, there is no way to ask for an offline-only run that refuses a provider, and the two files need two flags with names the operator chooses.

## Clarifications

### Session 2026-12-19

Autonomous run: each question was answered with the recommended option and recorded as a reversible lead decision.

- Q: Should an ordinary run without `--lane` also gain the lane block? → A: No. The block appears only with `--lane offline`, so existing results stay byte-identical (FR-006).
- Q: Which plan text is `song.mgl`: the planner's raw plan or the reviewed generation plan? → A: The reviewed generation plan, the same text `--plan-out` writes and the text the song was compiled from, so it reproduces `song.mid` at the run's seed (SC-002).
- Q: Does `--provider offline` count as a provider under `--lane offline`? → A: No. `offline` names the built-in planner, so it is allowed; every other provider value is refused (FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Make a song with the offline lane only (Priority: P1)

An operator with no network and no keys runs `studio song create --brief brief.json --input SONG --lane offline --until generate --out-dir OUT --json`. The command runs the brief, the offline plan, the review and the generation, writes `OUT/song.mid` and `OUT/song.mgl`, and its result lists the stages it ran and every provider stage it skipped with the reason, and states that no outbound connection was made.

**Independent Test**: Run the command in process on a scratch project with a planted brief; check the result's lane block, the two files (MIDI parses, MGL validates and compiles at the seed to the same notes), and that no provider call or attempt is recorded.

**Acceptance Scenarios**:

1. **Given** a brief and a project, **When** `--lane offline --until generate --out-dir OUT` runs, **Then** it exits 0, `OUT/song.mid` and `OUT/song.mgl` exist, and the result `lane` block has `name` "offline", `stages_run` ["brief", "plan", "review", "generate"] with `plan` made by the offline planner, `stages_skipped` listing the provider plan request, the provider repair turns and the role proposals, each with a reason, and `outbound_connections` 0.
2. **Given** the same run, **When** the result is read, **Then** `calls` is 0, `provider` is absent and the plan source is the offline planner.
3. **Given** `song.mgl`, **When** it is compiled with the result's seed, **Then** its notes equal those of `song.mid`.

### User Story 2 - The offline lane refuses a provider (Priority: P1)

**Acceptance Scenarios**:

1. **Given** `--lane offline --provider mock:...` (any provider other than offline), **When** the command runs, **Then** it exits 2 with `studio.usage.lane` and nothing is saved or sent.
2. **Given** `--lane` with another value, **When** the command runs, **Then** it exits 2 with `studio.usage.lane` and nothing is saved.
3. **Given** `--out-dir` with `--until` before generate, **Then** exit 2 with `studio.usage.out_dir` and nothing is saved.

### Edge Cases

- `--out-dir` follows the CLI's output rules: the folder must exist and lie outside the project (else `studio.io.output` / `studio.output.inside_project`), and an existing `song.mid` or `song.mgl` there is kept unless `--overwrite` is given (`studio.output.exists`).
- `--out-dir` together with `--out` or `--plan-out` is refused (`studio.usage.out_dir`), so one run never writes two different MIDI files.
- Without `--lane` the command behaves exactly as before (no `lane` block).
- `--resume` with `--lane offline` keeps the lane rules; `stages_run` lists every flow step done up to the reached step, including those of earlier calls of the same flow.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio song create` MUST accept `--lane offline`; another value exits 2 (`studio.usage.lane`) before anything is saved.
- **FR-002**: With `--lane offline` a `--provider` other than `offline` MUST be refused before anything is saved (exit 2, `studio.usage.lane`); `--provider offline` is allowed.
- **FR-003**: The result MUST carry `lane`: `name`, `stages_run` (the flow steps done up to the reached step, in order), `stages_skipped` (each `{stage, reason}`: `provider_plan_request`, `provider_plan_repair`, `role_proposals`), and `outbound_connections` 0.
- **FR-004**: `--out-dir DIR` MUST write `DIR/song.mid` (the generated song) and `DIR/song.mgl` (its reviewed generation plan, the text the song was compiled from) when the flow reaches generate; it is refused with `--out`/`--plan-out` or with `--until` before generate (`studio.usage.out_dir`).
- **FR-005**: The command option schema and the CLI reference MUST describe `--lane` and `--out-dir`.
- **FR-006**: Without `--lane` and `--out-dir` the result and files are byte-identical to before.

### Key Entities

- **Lane block**: name, stages run, stages skipped with reasons, outbound connection count.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 provider attempts are recorded in an offline-lane run; 3 skipped provider stages are listed, each with a reason.
- **SC-002**: Both files are written and agree (the MGL compiles at the seed to the notes of the MIDI file).
- **SC-003**: 100% of refused lane/out-dir combinations exit 2 before anything is saved.

## Assumptions

- The CLI's studio commands are network-free by construction (Qt-free, no network code); `outbound_connections` 0 states that fact, and the test proves no provider attempt is recorded.
- Role proposals stay a studio feature (MG-696 design 5/6); in the CLI they are always skipped, and the lane block names that.
