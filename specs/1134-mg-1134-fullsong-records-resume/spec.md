# Feature Specification: FS-C fullsong records and resume

**Feature Branch**: `feat/mg-1079a3-1134-s2b` (spec folder `specs/1134-mg-1134-fullsong-records-resume`)

**Created**: 2026-12-11

**Status**: Draft (specify..tasks run now under pipelined Spec Kit, schedule rule 2; implement waits until MG-1127 is
reported done)

**Input**: MG-1134 (Round 8 wave 4, group G18, paid safety for X06). Ledger scope: "FS-C (research hand-off
b9-fullsong-route-handoff.md): a checkpoint settings line, result.json aligned with aisong's fields, the kept .mid of
every song, and qualification on the mock adapter and on local Qwen. Files: the fullsong checkpoint and result writers,
their tests. Shared files: none." Ledger acceptance: "the checkpoint holds the settings line, and a resume after a
planted stop continues the same cell without resending an uncertain request; result.json carries the aisong fields;
every song is kept as .mid with its sha256; qualification passes on the mock adapter and on local Qwen (loopback, no paid
send); the feature's spec names the tests for each". Predecessor: MG-1127 (FS-A, `specs/1127-mg-1127-fullsong-safe-spend-path`
on `feat/mg-1127-1133-gen`): the mock window scripts (`window_ok`, `window_repair`, `window_tools`, `window_loop`,
`window_uncertain`), `--song-cap-usd`, the credit gate, replay by request hash (its FR-007) and the result fields `mock`,
`song_cap_usd`, `charged_usd`, `credit_gate_usd`, `stop_reason` (its FR-009). Its clarification: "MG-1134's settings line
binds a resume to the same cap."

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What may the settings line hold, given that checkpoints sit beside study records? → A: Only option values and
  hashes: no file paths (no ledger, key-ring, workspace or home path), no key material and no prompt text; the system
  suffix and the brief are recorded as their sha256, the share by its name and the budget profile by its hash.
- Q: How are decimal settings such as the song cap compared on a resume? → A: As their canonical text: USD amounts with
  exactly 6 fraction digits, integers in decimal, flags as `yes`/`no`; two runs match only when every recorded text is
  equal.
- Q: How does a test plant a stop in a fullsong run? → A: With the existing test-only kill hook (`--kill-send N
  --kill-ms M`, mock mode only, as the bench and aisong already use), extended to fullsong, and with MG-1127's
  `window_uncertain` script; there is no new planted-stop option and the hook is refused without `--mock yes`.
- Q: When does the local Qwen qualification pass if the local model writes poor windows? → A: It passes when the record,
  resume and kept-song rules hold (FR-001..FR-007), whatever `generation.status` the model reaches; a run that commits no
  song passes only its record and resume checks and reports the missing song as `failed`, never as kept.
- Q: How large is a qualification run? → A: Two windows (`--windows keys:` with the first two keys of the reference form),
  `--repairs 1`, `--critique 0`, per variant; local runs use `--timeout 900` and the test's own 900 s CTest timeout.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who runs the fullsong study arms (P = `plan_only`, T = `tool_use`) and must be able to
stop and resume a song cell without losing paid answers or paying twice, and must be able to compare a fullsong song with
an aisong song from the same fields; and the engineering lead, who must show before any paid fullsong send that the
records and the resume are safe on the mock adapter and on a local model. Today a fullsong checkpoint holds only request
events, so a rerun with other settings (another variant, cap, model or window selection) silently replays answers into a
different cell; the fullsong `result.json` names its outcome differently from aisong's; and the fullsong song is not kept
as a `.mid` with its sha256 the way every other experiment song is.

### User Story 1 - A resume continues the same cell and never resends an uncertain request (Priority: P1)

The research lead starts a fullsong run with `--checkpoint F`. The first line of F records the run's settings. The run
stops (a planted stop: the process is killed after an answer is saved, or a request times out after dispatch). The lead
reruns the same command: the saved answers are replayed with no send, the run continues from the next unanswered
request, and a request that was dispatched without a saved answer is not resent. A rerun with any different setting is
refused before any chain is built.

**Why this priority**: a paid study cell that is resumed with different settings, or that resends an uncertain request,
is not the registered cell and may be paid twice.

**Independent Test**: `fullsong.fsc_resume` (tests/qt/fs/fsc_records.cpp, slot `resume`), mock adapter only, both variants.

**Acceptance Scenarios**:

1. **Given** a new checkpoint file, **When** a fullsong run starts, **Then** the first line of the file is one settings
   line holding every setting that changes the requests or the limits (see FR-001), written and flushed before the first
   request is dispatched.
2. **Given** a mock run killed right after its first saved answer (planted stop), **When** the same command is rerun,
   **Then** the first answer is replayed (0 adapter sends for it), the remaining windows are sent, and the final song
   hash equals the hash of an uninterrupted run with the same settings.
3. **Given** a mock run with `--mock-script window_uncertain` (the second request times out after dispatch), **When** the
   same command is rerun, **Then** the uncertain request is sent 0 times, its window ends with `real.uncertain`, and the
   rerun's `result.json` counts it as uncertain.
4. **Given** a checkpoint written with one setting (for example variant `plan_only`, song cap 2.000000 USD, or window
   selection `all`), **When** a rerun gives a different value of any recorded setting, **Then** it exits 2 with
   `real.checkpoint_settings_mismatch` naming the first differing setting, before any chain, ledger or workspace change,
   and the checkpoint file is byte-unchanged.
5. **Given** a checkpoint file without a settings line (written before this feature), **When** a run uses it, **Then**
   it exits 2 with `real.checkpoint_settings_missing` and nothing is replayed or sent.

---

### User Story 2 - A fullsong result carries the aisong fields (Priority: P1)

The research lead compares fullsong and aisong songs in one table. A fullsong `result.json` carries the same top-level
`generation` and `final` blocks as aisong, with the same field names and meanings where the concept exists in fullsong,
plus its existing fields unchanged.

**Why this priority**: the study's analysis reads both commands' records with one reader; differently named fields are a
silent analysis error.

**Independent Test**: `fullsong.fsc_result_fields`: a mock run per variant; the record has every field of the aisong
field list (FR-004) with the stated types; every field the fullsong record had before this feature is still present with
the same value on the same inputs.

**Acceptance Scenarios**:

1. **Given** a completed mock fullsong run, **When** `result.json` is read, **Then** it has `generation.status`,
   `generation.provider_calls`, `generation.tool_calls`, `generation.usage` (input, output, cache write, cache read,
   reasoning tokens) and `generation.error`, and `final.revision`, `final.score_hash`, `final.metrics`,
   `final.song_kept` and `final.songs_folder`, with the aisong types.
2. **Given** the same run, **When** the record is compared with the same run's record on the build before this feature,
   **Then** every earlier field keeps its name and value (no removal, no renaming).
3. **Given** a run halted by a limit (song cap, credit gate) or an uncertain request, **When** the record is read,
   **Then** `generation.status` is `failed` or `partial` as defined in FR-005 and `generation.error` names the stop code.

---

### User Story 3 - Every fullsong song is kept as a .mid with its sha256 (Priority: P1)

Every fullsong run that ends with a song writes it as a type-1 standard MIDI file under the run's songs folder, with its
project file and its plan beside it, and lists it with its sha256 in the songs index, exactly as aisong and the bench
already do. The record says whether the song was kept.

**Why this priority**: the owner's standing rule keeps every experiment song importable into a DAW, never overwritten or
deleted, with its hash committed.

**Independent Test**: `fullsong.fsc_kept_song`: a mock run per variant; the `.mid` exists, its sha256 equals the index
row's and `final.song_kept` is true; a second run with the same settings gets its own run folder (nothing overwritten).

**Acceptance Scenarios**:

1. **Given** a mock fullsong run that produces a song, **When** it ends, **Then** `songs/<arm>/<unit>_s0.mid`
   exists, `songs/index.csv` has one row for it with the sha256 of those exact bytes, and the `.mid` re-imports with the
   same note count as the final score.
2. **Given** a run with no song (every window failed before any commit), **When** it ends, **Then** nothing is written to
   the songs folder, `final.song_kept` is false and the index is unchanged.
3. **Given** a songs folder that cannot be written, **When** the run ends, **Then** `final.song_kept` is false, the run
   exits 3 and `generation.error` is `real.song_not_kept`; no earlier song file is touched.

---

### User Story 4 - Qualification on the mock adapter and on local Qwen (Priority: P2)

Before any paid fullsong send, the engineering lead runs one qualification command per variant: on the mock adapter
always, and on local Qwen over loopback when an LM Studio server is reachable. Each qualification run makes a song,
resumes once after a planted stop, keeps the song and writes the aligned record; it never sends to a paid provider.

**Why this priority**: it is the go/no-go evidence that the records and resume work end to end on a real (local) model
before any paid cell.

**Independent Test**: `fullsong.fsc_qualify_mock` (always runs) and `fullsong.fsc_qualify_local` (loopback; skipped with
its skip code, never counted as passed, unless `MG1134_LOCAL_QUALIFY=1` is set and a local server answers).

**Acceptance Scenarios**:

1. **Given** the mock adapter, **When** the qualification runs for both variants, **Then** US1-US3 hold on each run, and
   the transport spy counts 0 transport attempts to any non-loopback host.
2. **Given** a reachable LM Studio server on 127.0.0.1, **When** the local qualification runs, **Then** it uses
   `--provider local`, every request goes to the loopback host, the song is kept, and a resume after a planted stop sends
   no request twice.
3. **Given** no reachable local server, or `MG1134_LOCAL_QUALIFY` not set to 1, **When** the local qualification runs,
   **Then** it exits with the test's skip code and prints why; the test is reported skipped, not passed (gates and agents
   never drive a local model that another lane may be using).

### Edge Cases

- A planted stop between writing the settings line and the first dispatch: the rerun accepts the same settings and sends
  the first request (no answer and no dispatch were recorded).
- A torn last line in the checkpoint (crash while writing): ignored as today when it is an answer or dispatch line; a torn
  or unreadable first line is refused as `real.checkpoint_settings_invalid` (exit 2), never treated as "no settings"
  and never replaced.
- Two settings lines in one file: refused as `real.checkpoint_settings_invalid` (exit 2).
- A setting that does not change the requests or limits (output folder, songs root, work folder, keep-copy target) may
  differ between runs and is not recorded.
- A dry run never writes a checkpoint settings line (a dry run creates no checkpoint).
- A replayed answer charges nothing; the resumed record's `charged_usd` is this process's charge only (MG-1127).
- Two runs on the same settings in one songs root: each gets its own run folder (`-2`, `-3`), nothing overwritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A fullsong run with `--checkpoint F` MUST, when F is new or empty, write as its first line one settings line
  (`event` = `settings`, schema `mg.fullsong_checkpoint/1`) holding: provider, model, variant, window selection, repairs,
  critique rounds, workers, max tokens, effort, timeout, check-draft, rich tools, no-think, mock, mock script, mock
  failing window, target, tool subset, tool-turn bound, request-bytes and tool-result-bytes bounds, guard families
  sha256, song cap (or null), share name (or null), budget profile hash (or null), brief sha256 (or null) and system
  suffix sha256 (every fullsong option on the branch that changes a request or a limit), each as canonical text (USD with 6 fraction digits, integers in decimal, flags `yes`/`no`); it
  MUST hold no file path, key material or prompt text, and MUST be flushed to disk before the first request is
  dispatched.
- **FR-002**: When F already has content, the run MUST read its first line as the settings line and compare every
  recorded setting with this run's values before any chain, ledger, workspace or song file is touched; any difference
  exits 2 with `real.checkpoint_settings_mismatch` and the name of the first differing setting (in FR-001 order); no
  settings line exits 2 with `real.checkpoint_settings_missing`; more than one settings line, or an unreadable one,
  exits 2 with `real.checkpoint_settings_invalid`. The file is not modified on any of these refusals.
- **FR-003**: With matching settings the run MUST replay saved answers and refuse uncertain requests exactly as MG-1127
  FR-007 defines (a saved answer is served only to a request with the same request hash; a request dispatched without a
  saved answer is never resent, `real.uncertain`).
- **FR-004**: A fullsong `result.json` MUST add a `generation` block with `status`, `provider_calls`, `tool_calls`,
  `usage` (`input`, `output`, `cache_write`, `cache_read`, `reasoning`), `replayed`, `uncertain` and `error` (string or
  absent), and a `final` block with `revision`, `score_hash`, `metrics`, `song_kept` and `songs_folder` (relative to the
  songs root), using aisong's names, types and meanings; every field the record had before this feature (including
  MG-1127's FR-009 fields) MUST keep its name and value.
- **FR-005**: `generation.status` MUST be `completed` when every selected window was accepted and the run did not halt,
  `partial` when a song was committed but at least one window failed or the run halted after a commit, and `failed` when
  no song was committed; `generation.error` MUST be the stop code (`real.song_cap`, `budget.credit_gate`,
  `real.uncertain`, the wire guard's halt reason or `real.song_not_kept`) and absent on `completed`.
- **FR-006**: Every fullsong run that commits a song MUST keep it through the same song keeper as aisong and the bench:
  the `.mid` (type-1 SMF), the project file and the plan, one row in `songs/index.csv` with the sha256 of the written
  `.mid`; the arm is the variant (`plan_only` or `tool_use`), the unit is the brief id when given and `fullsong`
  otherwise; nothing is overwritten (a taken name gets a numbered suffix, a taken run folder `-2`, `-3`).
- **FR-007**: A failure to write the kept song MUST set `final.song_kept` false, `generation.error` to
  `real.song_not_kept` and exit 3; it never deletes or rewrites another file in the songs folder.
- **FR-008**: The qualification tests MUST run both variants on the mock adapter every time, and on local Qwen only over
  a loopback address with `--provider local`, and only when the operator sets `MG1134_LOCAL_QUALIFY=1`; without that
  variable, or when no loopback server answers, the local test exits with its CTest skip code (77) and is never reported
  as passed. No qualification run reads a key file or sends to a paid provider.
- **FR-008a**: The test-only kill hook (`--kill-send N --kill-ms M`) MUST be accepted by fullsong only with `--mock yes`
  (exit 2 with `real.option_conflict` otherwise); qualification runs are two windows (`--windows keys:` with the reference form's first two keys),
  `--repairs 1`, `--critique 0`, per variant, and a local qualification passes on FR-001..FR-007 alone, whatever
  `generation.status` the local model reaches.
- **FR-009**: Tests MUST use temporary folders, mock adapters, planted stops and planted checkpoints only (local Qwen as
  in FR-008), and MUST NOT touch the frozen bin-root, the freeze worktree, the reserve build, the MidiGenesis-out folders
  or out/r6-holdout.

### Key Entities

- **Settings line**: the first checkpoint line; the settings that define one fullsong cell.
- **Fullsong record**: `result.json`, its earlier fields plus the aisong `generation` and `final` blocks.
- **Kept song**: the `.mid`, project file and plan of one run, with its index row and sha256.
- **Planted stop**: a test-only kill or timeout at a named point of a mock run.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of resume cases (both variants, planted kill and planted uncertain request), the uncertain request
  is resent 0 times and replayed answers cost 0 sends (US1).
- **SC-002**: A resumed run's final song hash equals the uninterrupted run's hash on the same settings in both variants
  (US1).
- **SC-003**: 100% of single-setting changes in the mismatch table are refused with exit 2 before any change, the
  checkpoint byte-unchanged (US1).
- **SC-004**: 100% of the aisong field list is present with the right type in both variants' records, and 0 earlier
  fields change (US2).
- **SC-005**: Every song-producing test run has exactly one index row whose sha256 equals the `.mid` bytes (US3).
- **SC-006**: Mock qualification passes for both variants with 0 non-loopback transport attempts; local qualification
  passes or is reported skipped, never passed without a server (US4).

## Assumptions

- MG-1127 lands first (its mock window scripts, song cap, credit gate and replay by request hash); this feature only adds
  the settings line, the record blocks, the kept song and the qualification tests on top of it.
- The tool-turn bound and the brief id are MG-1133's options; when MG-1133 has not landed they are recorded with their
  current defaults (the tool loop's bound, no brief id).
- Fullsong has no seed option (its windows come from the fixed reference form), so no seed is recorded in the settings
  line; the kept song's file name uses seed 0 (`<unit>_s0.mid`), and a later seed option would be added to the settings
  line by the feature that adds it.
- The research hand-off b9 (research/paper) is the source for FS-C; its wording is not copied here.
- `real_validation` stays a test tool in `tests/tools/`; the edits are confined to the fullsong checkpoint and result
  writers, so the shared aisong and bench paths are not changed.
