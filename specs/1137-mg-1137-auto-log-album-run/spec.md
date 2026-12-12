# Feature Specification: studio auto log addresses an album run

**Feature Branch**: `feat/mg-1108-1137-studio` (group branch: MG-1108, MG-1111, MG-1137)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1137 (Round 8 wave 3, G17). At 3190b5597 `studio auto log --run N` looks up only `auto/run-N`
(src/cli/studio/studio_auto.cpp), while `auto album` creates `auto-album/run-N` (include/midigenesis/composer/
autonomous_album.h, src/composer/autonomous_album.cpp) and its `log_run` is a decision-log index, not a run number.
Add an album selector (`--album-run N`) or have `auto album` return an id that `auto log` accepts. Source: research
proposal b63 P1 (docs/lab/research-review-audit/agents-1210b/b63-e31-round8-proposals.md on origin/research/paper,
citing 3190b5597; research rulings sections 46 and 49; ledger note: `--album-run N` on auto log and auto status,
refused together with `--run`; auto album returns run; log_run documented as a log index; tests A1-A8). Acceptance
(ledger): a test runs `studio auto album` then `studio auto log` on its run and succeeds; `auto log --run N` on
`auto/run-N` behaves exactly as today; the schema documents the selector; the spec names the tests.

## Clarifications

### Session 2026-12-12

Answered by the agent with reversible defaults (autonomous run; owner standing rule 2026-12-04).

- Q: Does `auto status` also get `--album-run`, as the ledger note and research's "for symmetry" suggest? → A: No, not
  in this feature. The ledger acceptance names `auto log` only; `auto status` reads a song run's `run_end` record and
  its output schema is the song-run schema, so an album route needs its own output contract. The album run's status is
  already in its `album_stop` record, which `auto log --album-run` returns. Recorded as a follow-up for research.
- Q: What does a missing selector exit with now that `run` is no longer required by the parameter schema? → A: exit 2
  `studio.usage.run` from the handler ("give exactly one of --run and --album-run"), the same exit and code as a bad
  `--run` value today.
- Q: Is the `album_run` member written for song runs (as false)? → A: No; it is written only for album runs, so song-run
  results stay byte-identical (FR-005).
- Q: Does `run` in the `auto album` result change the album decision records? → A: Yes, the `album_stop` record's
  evaluation (the result minus `checks`) gains `run`; the record count and kinds are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the decision log of an album run (Priority: P1)

A person (or the E31 entry script) runs `studio auto album` and then wants that run's decision records with the
hash-chain check. They pass the album run number the album command returned to `studio auto log --album-run N`.

**Why this priority**: today no `auto log` call can read an album run's log; E31's album arm cannot inspect its log.

**Independent Test**: `cli.r6_auto_log_album_run` against midigenesis_ws.

**Acceptance Scenarios**:

1. (A1) **Given** a fresh project and one `auto album --provider offline --seed 1` run on a development album brief,
   **When** `auto log --album-run <result.run>` runs, **Then** it exits 0, `run` equals that number, `album_run` is
   true, `chain.intact` is true and at least one record has `step.kind` `album_check`.
2. (A2) **Given** the same project, **When** `auto log --run <result.run>` runs, **Then** it exits 5
   `orch.auto.run_unknown` as today (the song route is unchanged).
3. (A3) **When** `auto log --album-run 99` runs, **Then** it exits 5 `orch.auto.run_unknown` and the message names
   `auto-album/run-99`.
4. (A6) **Given** a project with one song run (`auto run`) and one album run, both number 1, **When** both routes are
   read, **Then** each returns its own session's records (different record counts and kinds: `run_end` only in the
   song route, `album_stop` only in the album route).

---

### User Story 2 - Clear selectors and an album run number (Priority: P2)

The command refuses ambiguous selectors, and the album result names its run number so callers never parse a branch
name or mistake `log_run` for a run number.

**Why this priority**: prevents the E31 mistake (passing `log_run` to `--run`).

**Independent Test**: the same CLI test plus the catalog schema checks.

**Acceptance Scenarios**:

1. (A4) **When** `auto log` gets both `--run 1 --album-run 1`, or neither, **Then** it exits 2 `studio.usage.run`.
2. (A5) **When** `auto log --album-run 1 --trace` (or `--census-runs`, or `--trace-budget`) runs, **Then** it exits 2
   `studio.usage.trace` (the trace is song-loop only).
3. (A7) **Given** an `auto album` run, **Then** its result has `run` >= 1 equal to N in its `branch` `auto-album/run-N`,
   and the catalog output schema lists `run` and documents `log_run` as "decision-log index inside the album session,
   not a run number"; the `auto log` parameter schema documents `album_run`.
4. **Given** an existing song run, **When** `auto log --run N` (with and without `--trace`) runs, **Then** the result is
   the same as before this feature (`cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch` and
   `cli.r6_auto_no_promote` pass unchanged).

### Edge Cases

- `--album-run 0`, negative, or not a number: exit 2 `studio.usage.run` (the same rule as `--run`).
- An album run whose branch exists but whose album session is missing: exit 5 `orch.auto.run_unknown` naming the
  album run.
- An album run that stopped with `no_tracks`: the log still has its `album_budget` and `album_stop` records; read
  normally (A1's `album_check` condition applies to runs with tracks).
- The track loops' own sessions (`auto-album/run-N/<track>`) are not addressed by this selector; only the album
  session's log is read.
- `auto status`, `auto curve`, `auto faults`, `auto stop` are unchanged (song runs only; see Clarifications).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio auto log` MUST accept `--album-run N` (N a whole number >= 1), which reads the decision records
  of the autonomous album session on draft branch `auto-album/run-N` with the same record form and hash-chain check
  as `--run`; the result has `run` = N and `album_run` = true.
- **FR-002**: Exactly one of `--run` and `--album-run` MUST be given; both or neither exit 2 `studio.usage.run`.
- **FR-003**: An unknown album run exits 5 `orch.auto.run_unknown` with a message naming `auto-album/run-N`.
- **FR-004**: `--trace`, `--trace-budget` and `--census-runs` with `--album-run` exit 2 `studio.usage.trace`.
- **FR-005**: `auto log --run N` MUST behave exactly as before (same result members and bytes, same exits); the
  `album_run` member is written only for album runs.
- **FR-006**: The `auto album` result (mg.auto.album_run/1) MUST gain `run` (the album run number N of
  `auto-album/run-N`); its catalog output schema lists `run` and describes `log_run` as a decision-log index inside the
  album session, not a run number.
- **FR-007**: The `auto log` catalog parameter schema documents `album_run`, drops `run` from `required`, and states
  that exactly one of the two is given; the registry row summary and examples name the album route (an unknown album run
  example with exit 5).
- **FR-008**: Read only, offline, no provider contact; the core stays Qt-free.

### Key Entities

- **Album run number**: N of `auto-album/run-N`, counted separately from song runs (`auto/run-N`).
- **Decision-log index (`log_run`)**: the run index inside one session's decision log; not a run number.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A1-A7 pass in `cli.r6_auto_log_album_run` (cmake -P against midigenesis_ws, offline and mock only).
- **SC-002**: Existing auto suites pass unchanged: `cli.r6_auto_run`, `cli.r6_auto_exit_codes`, `cli.r6_auto_batch`,
  `cli.r6_auto_no_promote`, `cli.r6_auto_album`, `core.r6_auto_album_loop`, the other `cli.r6_auto_*` tests and the catalog/registry tests (A8 with `^(governance|docs)\.`).
- **SC-003**: The catalog (`--help`) shows `album_run` in the `auto log` parameters and `run` in the `auto album`
  output (checked in `cli.r6_auto_log_album_run`).

## Assumptions

- The E31 entry-script change (proposal P2) is a separate later id; this feature only provides the selector.
- The selector name follows the CLI's flag-to-parameter rule (`--album-run` -> `album_run`).
