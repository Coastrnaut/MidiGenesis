# Feature Specification: Factory: build the song record header from a run cell (record from-cell) (MG-3771)

**Feature Branch**: `feat/g-factory-followups`

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-3771: `midigenesis factory record from-cell --run RUN --cell N --song DIR` builds the
mg.factory.song/2 header and the send and result events from the run's files (run.json, the latest attempt's
record.json, the pool brief, the prompt manifest), so a factory run cell becomes a song record without hand assembly.
The runner records what the header needs and today lacks: a run id, the build's gated state and gate ref, and the
original send and reply times."

**Predecessors**: MG-3769 (passed). MG-3659 (the song record), MG-3689 (record version 2 and `--attempt` import),
MG-3654 (the prompt manifest), MG-3653 (brief pools) and MG-3656 (the runner) are passed and are reused unchanged.

**Background**: Music's Factory-200 turns each replied cell into a song folder with a hand-made script
(`MidiGenesis-tmp/f200/song-folders.sh`, the reference mapping for this feature). The script assembles the header in
Python from five files, takes the build's version and commit from the run envelope, names the gate in an environment
variable, uses the run label as the run id and stamps the send and result events with the time the script ran. This
feature moves that mapping into one product command, adds the missing facts to what the runner records for new runs,
and keeps older run folders usable through documented, marked fallbacks.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md (resolve clarify questions with documented
defaults), reported in the agent's summary.

- Q: Which attempt of a cell does from-cell use? → A: The latest attempt (the highest attempt number), as the reference
  script does. If that attempt is not a replied, ok, done, model-reached, non-mock, non-void, plugin-free attempt the
  cell is refused; an earlier good attempt is never picked silently.
- Q: Where is the pool read from? → A: `--pool FILE` when given, else `pool.json` in the run folder's parent folder
  (the arm folder, where the reference script finds it). The brief is the pool's brief with the cell's number.
- Q: Where does the run id come from for new runs? → A: The runner assigns it once, when a new run folder is planned,
  writes it to `run-id.json` in the run folder and copies it into every attempt record it writes. It is
  `run-<UTC time of planning, YYYYMMDDTHHMMSSZ>-<first 12 hex characters of the arm label>`. run.json is not changed, so
  plan hashes and consent are unaffected.
- Q: How does the runner know whether its build is gated? → A: It cannot see that by itself. `midigenesis_ws factory
  run`, `rerun` and `interleave` accept `--gate-ref TEXT` naming the gate record of the running build; with it every
  attempt record's build block says gated true with that ref, without it gated false. from-cell's own `--gate-ref`
  fills the ref only when the attempt does not already record a gated build, and is then marked as a fallback.
- Q: Which send attempt name does the send event carry for a rerun (attempt 2 or later)? → A: `first`, as in the
  reference script: a rerun resends the same planned bytes of the same cell; the reason names the attempt number
  (`runner_send_attempt_K`).
- Q: Is route api supported? → A: No. The F200 runs are route cli; an api arm is refused with
  `factory.from_cell_route` and nothing is written. A later id may add it.

### Session 2026-12-20 (clarify)

- Q: What exactly makes an attempt "voided" or "plugin-loaded"? → A: As the reference script tests them: voided when
  the attempt's send_identity.cell.void is true or send_identity.cell.stream.void_rule is a non-empty value;
  plugin-loaded when send_identity.cell.stream.plugins is a non-empty list or a non-empty value. A missing
  send_identity on a route cli attempt is refused too (the cli block cannot be filled).
- Q: When the attempt records build.gated false and from-cell is given `--gate-ref`, which wins? → A: `--gate-ref`
  (the person names the gate later); the header says gated true with that ref and from_cell lists `build.gate_ref`
  with source `--gate-ref`. When the attempt records gated true, `--gate-ref` is ignored and not listed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command turns a replied cell into a song record (Priority: P1)

Music runs `midigenesis factory record from-cell --run RUN --cell 7 --song RUN/songs/007` for a replied cell. The song
folder gets record.json (the version 2 header), request.txt, system.txt and reply.txt, and two events: the send and its
ok result. The folder then goes through `factory record check`, `factory post` and `factory deliver` as before.

**Why this priority**: it replaces the hand-made script for every song of the Factory-200 run.

**Independent Test**: plant a run folder (run.json, pool.json, a cell's request and system text re-assembled from a
built-in sheet, a replied attempt with a dev chart as its reply, run-id.json and a build block), run from-cell, then
record check, post and deliver.

**Acceptance Scenarios**:

1. **Given** a planted replied cell, **When** from-cell runs, **Then** it exits 0, the song folder's record check is
   clean with state replied, and `factory post` and `factory deliver` succeed on it (AC-1).
2. **Given** the same cell, **Then** the header's run_id, cell, purpose, build (version, commit, binary sha256, gated,
   gate ref), brief sha256 and seed, prompt sha256, arm label, model and effort, cli block, consent and order equal the
   values recorded in the run's files (AC-1), and the header's from_cell block lists no fallbacks.
3. **Given** the song folder already holds record.json, **When** from-cell runs again, **Then** it is refused with
   `factory.record_exists` and nothing changes.

---

### User Story 2 - Unsafe cells are refused and nothing is written (Priority: P1)

**Why this priority**: a song record is the provenance of a delivered song; a wrong one cannot be corrected later
(a record is written once).

**Independent Test**: plant one cell per refusal and check the exit code, the code and that the song folder does not
exist afterwards.

**Acceptance Scenarios**:

1. **Given** a cell whose latest attempt is not replied (state, class or bench state), **When** from-cell runs,
   **Then** it exits 5 with `factory.from_cell_refused` and the song folder is not created (AC-2).
2. **Given** a mock attempt, a voided attempt (send identity void or a stream void rule), an attempt with plugins
   loaded, or an attempt that did not reach the model, **Then** the same refusal and nothing is written (AC-2).
3. **Given** a cell whose prompt, re-assembled from the arm's sheet and the pool brief, has a different user or system
   sha256 than the plan, or whose pool brief's sha256 differs from the manifest's, **Then** it exits 5 with
   `factory.from_cell_prompt` and nothing is written (AC-2).
4. **Given** a cell with no attempt, a cell number not in the plan, a request.txt or reply.txt whose bytes do not hash
   to the recorded sha256, or a route api arm, **Then** it is refused (exit 5) and nothing is written.

---

### User Story 3 - Events carry the original times (Priority: P1)

**Why this priority**: the record's timeline must say when the song was really sent and answered, not when the
folder was assembled.

**Independent Test**: plant an attempt with known started_at_utc and ended_at_utc and read the two events.

**Acceptance Scenarios**:

1. **Given** an attempt with started_at_utc S and ended_at_utc E, **When** from-cell runs, **Then** the send event's
   time.utc is S, the result event's time.utc is E, both with their EST forms, and the header's created time is S
   (AC-3).

---

### User Story 4 - Older run folders still work, marked (Priority: P1)

**Why this priority**: the Factory-200 folders already written before this change must become song records too.

**Independent Test**: plant a run folder without run-id.json, without a run id or build block in the attempt, with an
envelope.json naming the made build, then run from-cell with and without `--gate-ref`.

**Acceptance Scenarios**:

1. **Given** an older attempt with no run_id, **When** from-cell runs, **Then** run_id is run.json's label and the
   from_cell block lists `run_id` with source `run.json label` (AC-4).
2. **Given** no build block in the attempt, **Then** build.version and build.commit come from envelope.json
   builds.made.id (`midigenesis VERSION@COMMIT`), build.binary_sha256 from the attempt's bench.settings.binary_sha256,
   and each is listed in from_cell (AC-4).
3. **Given** no gated build recorded and `--gate-ref TEXT` given, **Then** build.gated is true with gate_ref TEXT and
   from_cell lists `build.gate_ref` with source `--gate-ref`; without `--gate-ref`, build.gated is false and from_cell
   lists `build.gated` with source `not recorded` (AC-4).
4. **Given** an older attempt with no started_at_utc but a started_at epoch, **Then** the send time comes from the
   epoch and is listed; with neither, the current time is used and listed as `now` (AC-4).
5. **Given** an older folder with no envelope.json and no build block, **Then** it is refused with
   `factory.from_cell_build` (the build that made the song cannot be named) and nothing is written.

---

### User Story 5 - The runner records what the header needs (Priority: P1)

**Why this priority**: new runs should need no fallbacks.

**Independent Test**: plan and run a cell on the runner's test route; read run-id.json and the attempt record.

**Acceptance Scenarios**:

1. **Given** a new run folder, **When** it is planned, **Then** run-id.json holds `mg.factory.run_id/1` with the run
   id and the planning time, and a later plan of the same folder keeps it unchanged.
2. **Given** a run started with `--gate-ref "gate MG-1 run X"`, **When** a cell is sent, **Then** its attempt record
   carries run_id and build {version, commit, binary_sha256, gated true, gate_ref "gate MG-1 run X"}; without the
   option, gated false and no gate_ref.
3. **Given** a run folder planned before this change (no run-id.json), **When** it is run again, **Then** no run-id.json
   is created and attempts carry no run_id (from-cell uses the fallback).

### Edge Cases

- A cell with several attempts: only the latest is used (see Clarifications); its attempt number is recorded in
  from_cell.attempt and in the event reasons.
- The cell has no system.txt (a sheet with user placement): only request.txt is copied and the send event records
  system_sha256 `absent`; the plan row must then name no system sha.
- A song folder that exists but is empty is used; one with any file in it is refused with `factory.record_exists`.
- A write failure part way (disk full): the song folder this command created is removed, so a retry starts clean.
- An attempt held for an unresolved seam (state held) is refused (not replied).
- The pool given by `--pool` is not an mg.factory.pool/1 pool, or has no brief with the cell number: refused with
  `factory.from_cell_pool`.
- A sheet file arm (`sheet` ending in `.json`): the sheet is read relative to the run folder's parent folder and must
  hash to the arm's sheet_sha256; else `factory.from_cell_prompt`.
- A sent-brief arm (MG-3654 amendment 007) re-assembles from the sent brief, not the pool, so its prompt check fails
  and the cell is refused with `factory.from_cell_prompt`; such runs keep the reference script until a later id.
- Interleaved runs: each run folder of an interleave is planned separately and gets its own run id.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis factory record from-cell --run RUN --cell N --song DIR [--pool POOL.json] [--gate-ref TEXT]`
  MUST build a mg.factory.song/2 header from the run's files and write the song record: record.json, copies of the
  cell's request.txt and system.txt (when present) and the attempt's reply.txt, a `send` event naming request.txt and
  system.txt, and a `result` event naming reply.txt whose data is built from the attempt record exactly as
  `factory record event --attempt` builds it (MG-3689).
- **FR-002**: The header fields MUST be taken from: run_id = the attempt's run_id; cell = N; purpose = the attempt's
  purpose; mock = the attempt's mock (false); build = the attempt's build block; brief.sha256 and brief.seed = the pool
  brief's sha256 and seed; prompt = {mg.factory.prompt/1, the re-assembled manifest's sha256}; arm = {run.json label,
  route cli, the arm's model, the arm's effort, tools none}; cli = {the send identity's cli version, isolation flags,
  argv sha256 and auth mode}; consent = the attempt's consent_receipt_id; protocol_sha256 = run.json study protocol
  sha256 or null; order = the attempt's order stamp when present; created = the attempt's send time.
- **FR-003**: The header MUST carry a `from_cell` block {schema `mg.factory.from_cell/1`, attempt K, fallbacks: a list
  of {field, source}} naming every field taken from a fallback (FR-007); an empty list when none was needed.
- **FR-004**: from-cell MUST refuse, exit 5 and write nothing when: the cell is not in run.json; it has no attempt; the
  latest attempt's state is not replied, class not ok, bench state not done or bench reached_model not true; the
  attempt is a mock or its mock flag is not false; the send identity is void or names a void rule; plugins were loaded;
  the attempt's cell differs (all `factory.from_cell_refused`); or the arm route is not cli (`factory.from_cell_route`).
- **FR-005**: from-cell MUST re-assemble the prompt from the arm's sheet and the pool brief and refuse
  (`factory.from_cell_prompt`, exit 5, nothing written) unless the manifest's user sha256 equals the plan row's
  request_sha256, its system sha256 equals the plan row's system_sha256 (or both are absent), and its brief sha256
  equals the pool brief's sha256. It MUST also refuse (`factory.from_cell_refused`, exit 5, nothing written) when
  request.txt, system.txt or reply.txt do not hash to the recorded request, system and reply sha256. A pool that is not
  an mg.factory.pool/1 pool or has no brief N is refused with `factory.from_cell_pool` (exit 5).
- **FR-006**: The send event's time MUST be the attempt's send time and the result event's time the attempt's reply
  time (ended_at_utc), not the time the command runs (AC-3).
- **FR-007 (fallbacks for older folders)**: When the attempt lacks a field, from-cell MUST use: run_id → run.json label;
  build.version and build.commit → envelope.json builds.made.id; build.binary_sha256 → bench.settings.binary_sha256;
  build.gated/gate_ref (when the attempt has no build block or records gated false) → `--gate-ref` (gated true) or
  gated false when not given (a recorded gated true is kept and `--gate-ref` ignored); send time → started_at (epoch) or
  the current time; reply time → ended_at (epoch) or the current time. Each such field MUST be listed in from_cell
  (AC-4). With neither a build block nor a readable envelope build, it refuses with `factory.from_cell_build`.
- **FR-008**: The runner (`midigenesis_ws factory plan`, `run`, `rerun`, `interleave`, and the studio run page through
  the same runner) MUST write run-id.json (`mg.factory.run_id/1`, {run_id, created_utc}) once when it plans a new run
  folder and never change it; every attempt record it writes in a folder with run-id.json MUST carry that run_id.
- **FR-009**: `midigenesis_ws factory run`, `rerun` and `interleave` MUST accept `--gate-ref TEXT` (1..200 characters,
  no line breaks); every attempt record MUST carry build {version, commit, binary_sha256, gated, gate_ref when gated}
  from the running build, gated true only when `--gate-ref` was given. `--detach` passes the option on.
- **FR-010**: from-cell MUST send nothing and start no program; it only reads the run folder and writes the song
  folder (AC-5).
- **FR-011**: Nothing is written on any refusal; a failure after the first write MUST remove the song folder this
  command created (it was absent or empty before).
- **FR-013**: No secret is read or written: the header and both events pass the record's existing secret scan
  (MG-3659 `factory.record_secret`), and from-cell reads only the run folder files named in FR-001 and the pool.
- **FR-012**: The factory command's usage text and the factory section of `docs/cli/README.md` MUST document
  from-cell and `--gate-ref`.

### Key Entities

- **Run id file** (`run-id.json`): the run's id and planning time, written once at planning.
- **Attempt build block**: version, commit, binary sha256, gated, gate ref of the build that sent the cell.
- **from_cell block**: the attempt used and the fallback sources of a header built by from-cell.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On a planted replied cell, one command produces a song folder that passes record check, post and
  deliver, with 100% of the header fields named in FR-002 equal to the run's recorded values and 0 fallbacks (AC-1).
- **SC-002**: Each of the refusal cases of FR-004 and FR-005 (not replied, mock, void, plugins, prompt mismatch) exits
  5 and leaves 0 files behind (AC-2).
- **SC-003**: The send and result event times equal the attempt's recorded send and reply times in 2 of 2 events (AC-3).
- **SC-004**: An older planted folder (no run id, no build block, no gate) yields a clean record whose from_cell block
  lists every fallback used: run_id, build.version, build.commit, build.binary_sha256 and the gate (AC-4).
- **SC-005**: 0 programs are started and 0 network connections opened by from-cell (AC-5).

## Assumptions

- The reference mapping is `MidiGenesis-tmp/f200/song-folders.sh`; where this spec and the script differ the spec rules
  (run id, gate and time fallbacks are now marked instead of silent).
- The pool brief's sha256 is the brief sha the prompt manifest uses; run.json's brief_sha256 hashes the brief text
  sent and is not the header's brief sha.
- The runner's existing started_at_utc and ended_at_utc are the original send and reply times; older records may hold
  only the epoch fields.
- Post, deliver and notes keep their own options; from-cell does not run them.
- Tests use synthetic planted run folders and the dev chart fixture only; nothing is sent.
