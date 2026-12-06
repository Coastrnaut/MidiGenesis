# Feature Specification: Batch and script mode with transactional execution and transcript

**Feature Branch**: `feat/mg-696-819-headless-flows`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-697 (R6-070) Batch and script mode with transactional execution and transcript. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C20-R4, C20-R3, C07-R2 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: whole experiment procedures run as one recorded, re-executable script with all-or-nothing effect on the target branch (C20-R4, C07-R2), and the transcript is the trail the paper's negatives can point to (C20-R3). Basis: Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285 (record every step that produced a result); Pimentel et al. 2021, doi:10.1007/s10664-021-09961-9 (execution order must be explicit). Acceptance scenarios: an atomic script with a planted failing line leaves the target branch unchanged; a passing script commits once; replay of a transcript on the same build reports 100% line identity on fixtures; the transcript validates against its schema; acceptance test cli.r6_studio_script_kill_census (formerly experiment E24): 24 authored scripts (one per R6-004 song) x seeded failing-line positions x seeded TerminateProcess kills at line boundaries and inside the commit call leave the target branch with every change or none in 100% of atomic runs, lose no accepted revision, reopen without integrity errors, and replay to identical revision hashes; the per-line baseline shows at least one partial state (sensitivity check). Failure that must be detectable: an atomic script leaves partial changes, a transcript line lacks its hashes or exit code, or replay differs on the same build."

## Clarifications

### Session 2026-12-05

- Q: What is the script format? → A: JSON lines, one `mg.studio.cli/1` request envelope per line; comments are not
  allowed; the schema is `docs/cli/schema/studio-script.schema.json`. (FR-002, FR-008.)
- Q: Are provider lines allowed in atomic mode? → A: Yes, for the mock and replay providers only; consent and budget
  needs of every line are checked before the first line runs, so a script never stops half-way on a consent refusal.
  (FR-002, FR-012; edge case `studio.consent.script_provider`.)
- Q: What happens when the process is killed during a script? → A: The draft branch holds the partial work and the
  target branch is unchanged; recovery is the workspace's existing startup recovery (reopen); checked by
  `cli.r6_studio_script_kill_census`. (FR-005, US4.)
- Q: Are nested scripts allowed? → A: No; a line naming `run` or `replay` is refused before any line runs, exit 2.
  (Edge cases.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD. (FR-012.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a whole procedure as one all-or-nothing script (Priority: P1)

An experiment runner writes the steps of a procedure (lock a region, apply edits, apply a plan, read facts) as a
script file, one studio request per line, and runs it with `studio run --script steps.jsonl --atomic --transcript
out.jsonl` against a song. Either every step's change lands on the target branch as exactly one new version, or the
target branch is not touched at all and the partial work stays on a draft branch for inspection.

**Why this priority**: C20-R4 and C07-R2 need experiment procedures whose effect on the song is all-or-nothing; a
half-applied procedure makes a result unattributable.

**Independent Test**: run a passing script and a script with a planted failing line against copies of the same
fixture song; compare the target branch heads and version counts before and after.

**Acceptance Scenarios**:

1. **Given** a song and a script whose every line succeeds and at least one line changes the song, **When** the runner
   calls `studio run --script S --atomic --transcript T`, **Then** it exits 0, the target branch has exactly one new
   version whose content equals the draft branch head after the last line, and the result names the draft branch and
   the committed version.
2. **Given** the same script with a failing line planted at position k, **When** it runs with `--atomic`, **Then** the
   command exits with the failing line's exit code, the target branch head, version count and content hash are exactly
   as before, the draft branch exists and holds the work of lines 1..k-1, and the transcript names line k as failed.
3. **Given** `--atomic --continue-on-error` and a failing line, **When** it runs, **Then** every later line still runs on
   the draft (for diagnosis), the target branch is still untouched, and the exit code is the first failing line's.
4. **Given** a passing atomic script that changes nothing, **When** it runs, **Then** it exits 0 and the target branch
   gains no version (zero commits reported).
5. **Given** a script run without `--atomic`, **When** a line fails, **Then** lines run directly on their branches, the
   run stops at the failing line (unless `--continue-on-error`), earlier lines' versions stay, and the exit code is the
   first failing line's; this per-line mode is the baseline the kill census compares against.
6. **Given** a script whose target branch moved after the draft was created (another writer), **When** the final commit
   runs, **Then** it is refused as stale (exit 7, `ws.service.stale`) and the target branch is unchanged.

---

### User Story 2 - Reference earlier results inside a script (Priority: P1)

A line needs a value produced by an earlier line, such as the revision a lock line produced or a content hash; the
runner writes `{"$ref": "3.result.revision"}` in the line's params (or base revision) and the value is filled in from
line 3's response envelope before the line runs.

**Why this priority**: compare-and-run steps (base revisions) and chained steps need earlier outputs; without
references a script cannot be written ahead of time.

**Independent Test**: a script whose line 2 uses `{"$ref": "1.revision"}` as its base revision runs green; a reference
to a later line, a missing path or a line that failed is refused before that line runs.

**Acceptance Scenarios**:

1. **Given** line 2 with `"base_revision": {"$ref": "1.revision"}`, **When** the script runs, **Then** line 2 runs with
   line 1's resulting revision and succeeds.
2. **Given** a reference to the same or a later line, to line 0 or to a path that does not exist in that line's
   envelope, **When** that line is reached, **Then** the line fails with `studio.usage.script_ref` (exit 2) and, in atomic
   mode, nothing reaches the target branch.
3. **Given** a reference to a line that failed (with `--continue-on-error`), **When** it is reached, **Then** it fails with
   `studio.usage.script_ref`.

---

### User Story 3 - Transcript and replay (Priority: P1)

Every run writes a transcript (JSON lines): a header with the build identity (source commit, compiler full version,
build type; the binary's sha256 for information only), the script's sha256, the song's starting point (fixture hash
or start revision and content hash), the seed and the clock; one record per line with the request and its sha256, the
exit code, the error code if any, the result sha256, the revision and content hash after the line and the provider
labels; and a summary. `studio replay --transcript T` re-executes the recorded requests from the same start and reports
for every line whether exit code, result hash and content hash are identical.

**Why this priority**: C20-R3 needs the trail a negative result can point to, and re-execution is how the trail is
checked (Sandve rule 1; Pimentel: explicit execution order).

**Independent Test**: run a fixture script with `--seed` and `--clock` on `--input` fixtures, replay the transcript on the
same build with the same input, and read 100% line identity; validate every transcript line against its schema.

**Acceptance Scenarios**:

1. **Given** a transcript of a fixture run made with `--seed N --clock C`, **When** the runner calls
   `studio replay --transcript T --input F --seed N --clock C`, **Then** it exits 0 with `result.outcome` `identical` and
   identity rate 1.0 (every line identical).
2. **Given** a transcript whose recorded result hash was altered, **When** it is replayed, **Then** it exits 0 with
   `result.outcome` `differs` and names the line and the field that differs.
3. **Given** a replay whose seed or clock is not the recorded one, or whose song start (content hash) is not the
   recorded start, **When** it runs, **Then** it is refused before any line runs (`studio.usage.replay_pins` exit 2, or
   `studio.replay.start` exit 7).
4. **Given** any transcript written by `studio run`, **When** it is checked against
   `docs/cli/schema/studio-script.schema.json` (transcript definitions), **Then** every record validates, and a record
   with a missing hash or exit code is rejected by the schema.

---

### User Story 4 - Kill census: all or nothing under process kills (Priority: P1)

The acceptance test `cli.r6_studio_script_kill_census` (formerly experiment E24; a CTest acceptance test with no
experiment entry) runs 24 authored scripts, one per R6-004 song, on real persistent song workspaces, with seeded
failing-line positions and seeded process kills (TerminateProcess) at line boundaries and inside the final commit's
write transaction.

**Why this priority**: all-or-nothing must hold when the process dies, not only when a line fails (C07-R2).

**Independent Test**: the census itself; it prints its counts and fails on any violation. Each authored script has
5 lines. Per song (seed 20261203 + song number): 1 reference atomic run; 5 atomic runs killed after line 1..5; 2 atomic
runs killed at 2 seeded statements of the final commit's write transaction; 2 atomic runs with a failing line planted at
2 seeded positions; 1 per-line run killed after line 3; every killed atomic run is followed by one rerun to
completion. That is 11 runs plus 7 reruns per song, 432 runs in all, within the 1800 s test timeout.

**Acceptance Scenarios**:

1. **Given** each of the 24 scripts in atomic mode, killed at each seeded point, **When** the workspace is reopened,
   **Then** the target branch head is either the start head (none) or a version whose content hash equals the
   reference run's committed content hash (every change), in 100% of runs; the workspace integrity check reports no
   error; every version present before the run is still present.
2. **Given** a killed atomic run, **When** the script is run again to completion, **Then** the committed content hash
   equals the reference run's (replay to identical revision hashes).
3. **Given** the same scripts in per-line mode killed at an inner line boundary, **When** reopened, **Then** at least one
   run shows a partial state (sensitivity check: the census can see partial effects).
4. **Given** a planted failing line at each seeded position in atomic mode, **When** run, **Then** the target is
   unchanged in 100% of runs.

### Edge Cases

- Empty script, a blank line, a line that is not a JSON object or has no string `command`: refused before any line runs
  (`studio.parse.script`, exit 4); comments are not allowed.
- A line naming `run` or `replay` (nested script): refused before any line runs (`studio.usage.nested_script`, exit 2).
- A line naming an unknown command: refused before any line runs (`studio.usage.unknown_command`, exit 2).
- A line whose command needs consent or a budget (a provider command) and does not name the mock or replay provider:
  refused before the first line runs (`studio.consent.script_provider`, exit 8), so a script never stops half-way on consent.
- In atomic mode a line that names a branch other than the target: refused (`studio.usage.script_branch`, exit 2); a line
  without a branch runs on the draft.
- Script file larger than 4 MiB or more than 10 000 lines: refused (`studio.usage.script_size`, exit 2).
- Transcript path inside the project, existing without `--overwrite`, or in a missing folder: refused like every studio
  output (exit 7 / 7 / 3) before any line runs.
- `--dry-run`: the run executes against the scratch copy (or in memory); nothing is persisted; the transcript is not
  written (reported with `written: false`).
- Draft branch name collision: a numeric suffix is added; existing branches are never reused.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The studio command family MUST offer `studio run --script FILE --transcript FILE [--atomic]
  [--continue-on-error] [--branch TARGET]` and `studio replay --transcript FILE`, both on `midigenesis_ws` (persistent
  `--project DIR`) and on both hosts with `--input FILE`; registered in the one studio command table with catalog
  records.
- **FR-002**: A script MUST be JSON lines, one `mg.studio.cli/1` request envelope per line (`command`, optional `params`,
  optional `base_revision`, optional `schema`), no comments; the whole script is parsed and checked (size, JSON, known
  command, nesting, consent needs) before the first line runs.
- **FR-003**: Lines MUST run in file order. A params value or base revision of the exact form `{"$ref": "N.path"}` MUST be
  replaced, before the referring line runs, by the value at dotted `path` in line N's response envelope (N from 1, earlier than
  the current line, and successful; the path is dot-separated keys of the envelope, a decimal key indexes an array
  from 0; only an object with the single key `$ref` is a reference); otherwise the line fails with `studio.usage.script_ref` (exit 2).
- **FR-004**: Each line MUST get the same parameter validation, base-revision check and handler as the same request
  given to `studio <command>` directly, against the song the run opened.
- **FR-005**: With `--atomic` the run MUST create a new draft branch from the target head, run every line on the draft,
  and, only when every line succeeded, append exactly one version to the target branch whose content equals the draft
  head (a version of kind restore made by the existing revision restore operation, reason naming the script sha256),
  checked against the target head read at the start (stale: exit 7, nothing written). When any line fails, the
  target branch MUST NOT change and the draft branch MUST be kept and named in the result. A script that changed
  nothing commits nothing.
- **FR-006**: Without `--atomic`, lines MUST run directly on their branches; the run stops at the first failing line
  unless `--continue-on-error`.
- **FR-007**: The exit code of a failing run MUST be the exit code of its first failing line (the studio exit table);
  the error object names that line; the result object (per-line summary, draft, commit) is printed beside the error.
- **FR-008**: The transcript MUST be JSON lines (values never null: an empty string or 0 means none): a header (schema id, build identity: source commit, compiler with full
  version, build type, engine version; binary sha256 marked informational; script sha256; song start: input file
  sha256 when `--input`, start branch, revision and content hash; seed; clock; flags), one record per executed line
  (line number, command, request as given, resolved request sha256, exit code, error code or null, result sha256,
  branch, revision and content hash after the line, provider labels) and a summary (counts, outcome, draft, committed
  version or null). Provider labels are the `provider.label` (or `provider` string) values a line's result reports;
  a command that reports none records an empty list. It MUST validate against `docs/cli/schema/studio-script.schema.json`.
- **FR-009**: The transcript MUST be written like every studio output (refused inside the project, when it exists
  without `--overwrite`, or when its folder is missing; these checks run before the first line), also when a line
  failed; not written under `--dry-run`. A run refused before the first line (pre-checks) executes nothing and writes no
  transcript; the error envelope is its record.
- **FR-010**: `studio replay --transcript FILE` MUST re-execute the recorded requests with the recorded flags from the
  recorded start and report per line whether the exit code, result sha256 and content hash are identical, with
  `result.outcome` `identical` or `differs`, the identity rate and the differing lines and fields; a seed or clock other
  than the recorded one is refused (`studio.usage.replay_pins`, exit 2), a different start content hash is refused
  (`studio.replay.start`, exit 7); a transcript recorded without `--seed` or without `--clock` is refused as not
  replayable (`studio.usage.replay_pins`, exit 2); a build identity that differs is reported as a warning, never refused.
- **FR-011**: Replay MUST NOT persist anything to a project: with `--project` it requires `--dry-run` (else
  `studio.usage.replay_project`, exit 2).
- **FR-012**: Offline only: zero outbound connections, no provider contact, no process launches, 0 USD; provider lines
  are limited to the mock and replay providers once such commands exist; a script never switches a line to another
  provider and never resends a line (a failed line stays failed in the transcript; rerunning is the person's new run).
- **FR-015**: The transcript holds requests, hashes, exit codes, revision ids and the build identity only: no
  credentials, no prompt or provider transcript text, and no absolute path of the person's machine other than what the
  person wrote into the script lines themselves.
- **FR-016**: Evidence: the kill census prints one summary line with its counts and writes its per-run report to
  `r6_studio_script_kill_census.txt` in the test's build folder; `cli.r6_studio_script` keeps its transcripts in its
  work folder; the lead copies both to `.autonomy/evidence/MG-697/`.
- **FR-013**: The studio action audit coverage map, the generated command catalog page and the studio action audit MUST
  list both commands (governance.r6_studio_action_audit, governance.r6_studio_catalog_docs).
- **FR-014**: The command library stays Qt-free; atomicity reuses the workspace's existing branch and restore operations,
  not a new transaction mechanism.

### Key Entities

- **Script**: ordered list of request envelopes (one per line); identified by its sha256.
- **Line record**: the per-line transcript entry (request, hashes, exit, revision after).
- **Transcript**: header + line records + summary; the trail a result points to.
- **Draft branch**: the branch an atomic run works on (`script-<12 hex of the script sha256>[-n]`), kept for
  inspection.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In `core.r6_studio_script_atomic`, a passing atomic script adds exactly 1 version to the target and a
  script with a planted failing line adds 0, on 100% of the cases tested.
- **SC-002**: In `core.r6_studio_script_refs`, every valid reference resolves and every invalid reference (later line,
  line 0, missing path, failed line) is refused with exit 2 (100%).
- **SC-003**: In `cli.r6_studio_replay`, replay on the same build of fixture transcripts reports 100% line identity, and
  an altered transcript is reported as `differs` with the right line.
- **SC-004**: In `cli.r6_studio_script`, every transcript record of the test runs validates against the schema and a
  record missing a hash or exit code is rejected.
- **SC-005**: In `cli.r6_studio_script_kill_census`, 24 scripts x seeded kill points and failing positions give
  all-or-nothing target states in 100% of atomic runs, 0 lost versions, 0 integrity errors, identical committed content
  hashes on rerun, and at least 1 partial state in the per-line baseline.

## Assumptions

- Lines address the song the run opened; file paths inside lines resolve against the process working directory like
  any studio option.
- The build identity comes from the existing build provenance (MG-645); the CMake preset is not known to the binary,
  so the header records the build type and leaves the preset to the experiment manifest (MG-786).
- The kill census uses the existing fault-injection approach (helper process killed with TerminateProcess, real SQLite
  workspace, test-only statement hook) and its reopen check is the workspace's existing graph verification.
- Provider-backed studio commands arrive later (MG-696); until then no line can contact a provider.
- Dependencies: MG-662 (studio core), MG-690 (branch and restore commands), MG-659 (R6-004 songs), MG-651/652.
