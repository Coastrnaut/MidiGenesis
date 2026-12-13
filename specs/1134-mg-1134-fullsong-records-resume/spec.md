# Feature Specification: FS-C fullsong records and resume

**Feature Branch**: `feat/mg-1134-records` (spec folder `specs/1134-mg-1134-fullsong-records-resume`)

**Created**: 2026-12-11

**Status**: Extended 2026-12-12 (MG-1127 and MG-1133 are in the tree; the record fields MG-1147, MG-1149 and MG-1153
read, and the ledger's added acceptance items, are User Stories 5-9)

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

**Extension input (2026-12-12)**: three features read records this feature did not specify. MG-1147 needs one shared
tool-result log with a stated retention rule and a cell name; MG-1149 needs the raw window records and a lineage record
per exported note (its contract `contracts/q10-input-records.md`); MG-1153 needs one usage row per request with the bound
computed before the send (its 14 columns). The ledger also added acceptance items to MG-1134: the actual effort with
latency and truncation, a batch summary with `unrun` rows and rates per route, a re-export from saved answers, a pause
with receipt and restart point, a check that notices a changed `.mid` byte, a manifest of the kept files, a per-window
complete/missing list with note counts, and an empty timeout classed apart from a rejected answer.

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

### Session 2026-12-12

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: At which exact moment does the kill hook stop a fullsong run, so that a test never depends on timing? → A: `--kill-ms 0`
  kills the process right after the answer of request N is saved in the checkpoint (nothing is uncertain); `--kill-ms M`
  with M > 0 waits M milliseconds after the dispatch of request N is recorded and kills before the answer arrives (request
  N is uncertain). Both need `--checkpoint`.
- Q: The owner's item says "pause stops at section end"; what is the unit? → A: The window. Windows are generated per track,
  each inside one section, so the run never reaches a moment where one section is finished for all tracks before the next.
- Q: May a record state what the product only assumes, for example a tier the provider did not report? → A: No. It is `-`,
  and MG-1153 then refuses the file; a missing value must not look like a checked one.
- Q: Which arm name does `records/song.json` use? → A: `GEN` for the tools-study route, `P+` for `plan_only`, and the variant
  name (`tool_use`, `offline`) for any other run; MG-1149 accepts only the first two, so the others are refused there by
  name rather than judged.
- Q: Does an answer served from the checkpoint change the origin of its notes? → A: No. The notes keep the origin and the request id
  of the saved answer; `answer_source` says `checkpoint` instead of `provider`.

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
2. **Given** a mock run killed right after its first saved answer (`--kill-send 1 --kill-ms 0`), **When** the same command is rerun,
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
   exits 3 and `generation.error` is `real.record_write`; no earlier song file is touched.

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

### User Story 5 - One tool-result log that every tool call writes to (Priority: P1)

Whoever checks a tool-use song reads one log, `tool-results.jsonl` in the run folder, with one row per tool call in call
order: what was called, with which arguments, what came back and for which window attempt. The tools study's own receipt
rows (MG-1147) go to the same log through the same writer; there is no second log.

**Why this priority**: MG-1147's replay and MG-1149's lineage check both start from this log; without it neither can run
on a product record.

**Independent Test**: `fullsong.fsc_tool_log`: a mock `tool_use` run; the rows equal the tool calls made, per window and in
order; a long result keeps only its first 4096 bytes and its full hash and size; a second run in the same folder starts a
new log and keeps the old one.

**Acceptance Scenarios**:

1. **Given** a mock `tool_use` run whose windows each call one tool, **When** it ends, **Then** the log has one
   `tool_result` row per call with the fields of FR-010, and the count per window equals `window_outcomes[i].tool_calls`.
2. **Given** a tool result longer than 4096 bytes, **When** its row is written, **Then** `output_kept` holds the first 4096
   bytes (cut on a character boundary), and `output_bytes` and `output_sha256` describe the whole result.
3. **Given** a run folder that already holds a tool-result log, **When** a run starts there, **Then** the old log is
   renamed with the next free number and the new run's rows start at order 1.
4. **Given** a `plan_only` or `offline` run, **When** it ends, **Then** no tool-result log exists.

---

### User Story 6 - Every note of the song can be traced to its cause (Priority: P1)

The independent lineage checker (MG-1149) and the research lead open one folder, `records/`, in the run folder. It holds
the answers as received, the result of every request, the engine's own material, the merged song before export, the
exported `.mid` and one lineage record per exported note naming the origin and the answer or tool result it came from. A
note whose cause cannot be established says so and is counted.

**Why this priority**: without these records no song can be attributed to a model, which is the study's endpoint.

**Independent Test**: `core.fullsong_records` (planted inputs, hand-written expected rows) and `fullsong.fsc_lineage` (mock
runs): every exported note has exactly one current record; the planted unattributed note is counted.

**Acceptance Scenarios**:

1. **Given** a mock `plan_only` run of two provider windows, **When** it ends, **Then** every note those windows added is
   `model_direct` with the request id of the accepted answer, and every note of the other windows is `native_autonomous`.
2. **Given** a window answer that repeats a note a tool returned earlier in the same attempt, **When** the records are
   written, **Then** that note is `model_selected_tool` and names the tool result's id.
3. **Given** two identical notes in one song, **When** the records are written, **Then** each has its own record: the
   exporter moves them apart (transforms `smf_overlap_trim` and `smf_overlap_shift`), and any records that still describe
   the same exported note are numbered 0, 1, ... by `multiplicity_index`.
4. **Given** a note whose end the exporter moved to make room for the next one, **When** the records are written, **Then**
   its record carries the exported end and the transform `smf_overlap_trim`.
5. **Given** a final note that no merged answer or engine window explains, **When** the records are written, **Then** its
   origin is `unattributed` and `records.unattributed_notes` in `result.json` counts it.

---

### User Story 7 - Every request has a usage row with the bound computed before the send (Priority: P2)

The spend checker (MG-1153) reads `usage.tsv` in the run folder: one row per request sent to Claude, with the worst case
that was reserved before the send and the usage the provider reported after it.

**Why this priority**: it is the only way to show that the reserved bound was never below what was billed.

**Independent Test**: `fullsong.fsc_usage_rows`: a Claude mock run on a planted key ring; the file's header is exactly
MG-1153's 14 columns, the rows equal the requests sent, and `core.fullsong_records` checks the row text.

**Acceptance Scenarios**:

1. **Given** a Claude mock run with two requests, **When** it ends, **Then** `usage.tsv` has the header and two rows whose
   `e_micro_usd` equals the request's reserved worst case in micro-USD.
2. **Given** a request that timed out without reported usage, **When** its row is written, **Then** every usage, tier and
   fee column is `-`.
3. **Given** a resumed run, **When** it replays an answer, **Then** it writes no row for it, and the rows of the earlier
   process are kept.
4. **Given** a local or Claude Code CLI run, **When** it ends, **Then** no `usage.tsv` is written (no price applies).

---

### User Story 8 - A run can be paused between windows and continued (Priority: P2)

The operator creates a pause file. The run finishes the window it is in, sends nothing more, records where it stopped and
ends. While the file exists every rerun sends nothing. Once it is removed, the same command continues at the recorded
window.

**Why this priority**: lanes pause for quiet windows; today the only way is to kill the process, which can leave a paid
request uncertain.

**Independent Test**: `fullsong.fsc_pause`, mock adapter only.

**Acceptance Scenarios**:

1. **Given** a pause file that exists before the first window, **When** the run starts, **Then** 0 requests are sent, the
   run exits 3, `generation.error` is `real.paused` and `pause.restart_window` names the first window not started.
2. **Given** a pause file created while a window is being answered, **When** that window ends, **Then** its answer is
   saved, the next window is not started and the checkpoint holds one `paused` line naming it.
3. **Given** the pause file removed, **When** the same command is rerun, **Then** the saved windows are replayed with 0
   sends, the rest is sent and the song hash equals an uninterrupted run's.
4. **Given** a request that was already uncertain, **When** the run is paused and continued, **Then** it is never resent.

---

### User Story 9 - A batch is summarised honestly and kept songs are checked (Priority: P2)

The research lead lists the planned cells of a batch, some not yet run. One command reports every cell, marks the ones
without a record `unrun`, gives completion and qualification rates per route, and notices when a kept `.mid` or record
file no longer has the recorded hash.

**Why this priority**: a summary that omits unrun or damaged cells overstates the result.

**Independent Test**: `fullsong.fsc_summary`: two finished mock runs and one unrun cell; then one planted byte change.

**Acceptance Scenarios**:

1. **Given** a list of three cells of which two ran, **When** the summary runs, **Then** it has three rows, one `unrun`,
   and the rates count the unrun cell in the denominator.
2. **Given** one changed byte in a kept `.mid`, **When** the summary runs, **Then** that cell is `sha256_mismatch`, is not
   qualified, and the command exits 5 naming it.
3. **Given** a complete checkpoint and a lost songs folder, **When** the run is repeated, **Then** the `.mid` is written
   again with the same sha256 and 0 requests are sent.

### Edge Cases

- A planted stop between writing the settings line and the first dispatch: the rerun accepts the same settings and sends
  the first request (no answer and no dispatch were recorded).
- A cut-off line in the checkpoint (crash or full disk while writing) may stand for a request that was sent: the request
  it names is uncertain and never sent again (FR-019). A torn or unreadable first line is refused as `real.checkpoint_settings_invalid` (exit 2), never treated as "no settings"
  and never replaced.
- Two settings lines in one file: refused as `real.checkpoint_settings_invalid` (exit 2).
- A setting that does not change the requests or limits (output folder, songs root, work folder, keep-copy target) may
  differ between runs and is not recorded.
- A dry run never writes a checkpoint settings line (a dry run creates no checkpoint).
- A replayed answer charges nothing; the resumed record's `charged_usd` is this process's charge only (MG-1127).
- A run folder used twice: the earlier `records/` folder, tool-result log and `result.json` are renamed with the next
  free number, never overwritten; `usage.tsv` is appended to.
- The workflow itself ends with an error: `records/` is still written with the requests, answers and tool results known so
  far, and the run exits 3.
- The disk fills up after an answer arrived: the other files are still tried, so that a paid answer is saved wherever
  possible; then the run stops (FR-020).
- A window answer that is valid but loses its place to an earlier overlapping window is listed as `conflict` and adds no
  lineage records.
- A run whose records cannot be written completes its song and reports `records.error`; it exits 3, because a song without
  records cannot be attributed.
- An answer may change or remove a note that is already in the song. The changed note has no record that explains it and is
  `unattributed`; it is never guessed.
- The records folder holds answer text, like the checkpoint beside it. It stays in the gitignored output folder; only
  hashes and paths are ever committed.
- Two runs on the same settings in one songs root: each gets its own run folder (`-2`, `-3`), nothing overwritten.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A fullsong run with `--checkpoint F` MUST, when F is new or empty, write as its first line one settings line
  (`event` = `settings`, schema `mg.fullsong_checkpoint/1`) holding: provider, model, variant, window selection, repairs,
  critique rounds, workers, max tokens, effort, timeout, check-draft, rich tools, no-think, mock, target, tool subset,
  tool-turn bound, loop-turn budget (or null), cell time cap (or null), request-bytes and tool-result-bytes bounds, guard
  families sha256, song cap (or null), share name (or null), budget profile hash (or null), brief id and sha256 (or null),
  seed (or null) and system suffix sha256 (every fullsong option on the branch that changes a request or a limit), each as canonical text (USD with 6 fraction digits, integers in decimal, flags `yes`/`no`); it
  MUST hold no file path, key material or prompt text, MUST leave out the mock script (it describes the simulated
  provider, not the requests, and MG-1127's resume test changes it between runs), and MUST be flushed to disk before the first request is
  dispatched.
- **FR-002**: When F already has content, the run MUST read its first line as the settings line and compare every
  recorded setting with this run's values before any chain, ledger, workspace or song file is touched; any difference
  exits 2 with `real.checkpoint_settings_mismatch` and the name of the first differing setting (in FR-001 order); no
  settings line exits 2 with `real.checkpoint_settings_missing`; more than one settings line, or an unreadable one,
  exits 2 with `real.checkpoint_settings_invalid`. The file is not modified on any of these refusals. The refusal of a file
  without a settings line says what to do: start again with a new checkpoint file; the old one stays as it is.
- **FR-003**: With matching settings the run MUST replay saved answers and refuse uncertain requests exactly as MG-1127
  FR-007 defines (a saved answer is served only to a request with the same request hash; a request dispatched without a
  saved answer is never resent, `real.uncertain`).
- **FR-004**: A fullsong `result.json` MUST add a `generation` block with `status`, `provider_calls`, `tool_calls`,
  `usage` (aisong's `reported`, `input_tokens` and `output_tokens`, plus `cache_creation_tokens`, `cache_read_tokens` and
  `reasoning_tokens`), `effort` (the setting sent, or `provider_default`), `latency_ms` (`total`, `max`), `truncated` (the
  number of answers cut at the output limit), `replayed`, `uncertain` and `error` (string or absent), and a `final` block with `revision`, `score_hash`, `metrics`, `song_kept` and `songs_folder` (relative to the
  songs root), using aisong's names, types and meanings; every field the record had before this feature (including
  MG-1127's FR-009 fields) MUST keep its name and value.
- **FR-005**: A run commits a song when at least one selected window was accepted (an `offline` run: when the engine
  composed the song). Engine windows beside a provider selection do not count, so a run whose selected windows all failed
  commits nothing. `generation.status` MUST be `completed` when every selected window was accepted and the run did not halt,
  `partial` when a song was committed but at least one window failed or the run halted after a commit, and `failed` when
  no song was committed; `generation.error` MUST be the stop code (`real.song_cap`, `budget.credit_gate`,
  `real.uncertain`, `real.paused`, the wire guard's halt reason, `real.record_write`, or else the first failed window's
  failure code) and absent on `completed` unless the kept song could not be written (FR-007). A window is accepted when its answer passed the checks and was merged.
- **FR-006**: Every fullsong run that commits a song MUST keep it through the same song keeper as aisong and the bench:
  the `.mid` (type-1 SMF), the project file and the plan, one row in `songs/index.csv` with the sha256 of the written
  `.mid`, and a copy of the records manifest (FR-013) beside it; the arm is the variant (`plan_only` or `tool_use`; with `-cli` added on the Claude Code CLI backend, so its songs are never pooled), the unit is the brief id when given and `fullsong`
  otherwise, the seed is the study seed or 0; nothing is overwritten (a taken name gets a numbered suffix, a taken run folder `-2`, `-3`).
- **FR-007**: A failure to write the kept song MUST set `final.song_kept` false, `generation.error` to
  `real.record_write` and exit 3; it never deletes or rewrites another file in the songs folder.
- **FR-008**: The qualification tests MUST run both variants on the mock adapter every time, and on local Qwen only over
  a loopback address with `--provider local`, and only when the operator sets `MG1134_LOCAL_QUALIFY=1`; without that
  variable, or when no loopback server answers, the local test exits with its CTest skip code (77) and is never reported
  as passed. No qualification run reads a key file or sends to a paid provider.
- **FR-008a**: The test-only kill hook (`--kill-send N --kill-ms M`) MUST be accepted by fullsong only with `--mock yes`
  and `--checkpoint` (exit 2 with `real.option_conflict` otherwise); with `--kill-ms 0` it stops the process right after
  answer N is saved, with M > 0 it stops it M milliseconds after dispatch N is recorded and before any answer; a local
  qualification, which is not a mock run, uses a pause file (FR-015) created during the first window as its planted stop; qualification runs are two windows (`--windows keys:` with the reference form's first two keys),
  `--repairs 1`, `--critique 0`, per variant, and a local qualification passes on FR-001..FR-007 alone, whatever
  `generation.status` the local model reaches.
- **FR-010**: Every tool call of a provider window (delivered or refused) MUST write one row to the run's
  `tool-results.jsonl`, through one shared writer that also writes MG-1147's `gen_receipt` rows. A `tool_result` row holds
  `kind`, `order` (1-based), `cell`, `window`, `attempt` (0-based), `tool`, `call_id`, `result_id`, `args`, `args_sha256`,
  `handler_digest`, `outcome` (`delivered` or `refused`), `refusal_code` (refused only), and for a delivered result
  `output_sha256`, `output_bytes`, `output_kept` (the retention rule: at most the first 4096 bytes) and `notes` (the notes
  the result offers, each as role, on, off, pitch, velocity). The GEN route keeps its `gen_receipt` rows only. A cell is
  named `<experiment>/<unit>/s<seed>/<arm>` and `result.json` carries it as `cell_id`.
- **FR-011**: Every fullsong run whose workflow ended, also with an error, MUST write `records/` in the run folder, also when no song was
  committed (then `song.mid` is absent and `sidecar.jsonl` is empty, and the rejected answers are still kept), with the files and fields of
  data-model.md "Records folder" (arm `GEN`, `P+` or the variant name): `song.json`, `run.json`, `answers.jsonl` and `answers/`, `wire.jsonl`,
  `receipts.jsonl`, `native.jsonl`, `snapshot.jsonl`, `supersede.jsonl`, `merged.jsonl`, `sidecar.jsonl` and `song.mid`,
  using the field names of MG-1149's input contract.
- **FR-012**: `sidecar.jsonl` MUST hold exactly one current record per exported note with `note_id`, `origin`, `cause_ref`,
  `transform_chain`, `parent_note_id`, `multiplicity_index`, `state`, `binary_identity`, `run_label` and `tuple`. Origins
  are `model_direct`, `model_selected_tool`, `deterministic_expansion`, `native_autonomous` and `silent_fallback`; a note
  without an established cause has the status `unattributed`, an empty cause, and is counted. A tool-selected note names the latest
  delivered result of the same window attempt that offers the identical note.
- **FR-013**: `records/manifest.json` MUST list every other file of the folder with its sha256 and size, the cell, the model
  and the kept song's path relative to the songs root with its sha256.
- **FR-014**: Every request sent to the Claude API MUST append one row to `usage.tsv` with exactly the columns
  `request_id`, `lane`, `bound_version`, `e_micro_usd`, `input`, `cache_read`, `cache_write_5m`, `cache_write_1h`, `output`,
  `size_tier`, `service_tier`, `priority_tier`, `batch_tier`, `fees`. `e_micro_usd` is the worst case reserved before the
  send; `request_id` is unique in the file; `lane` is the experiment name. Values the provider did not report are `-`,
  never zero.
- **FR-015**: With `--pause-file PATH` (needs `--checkpoint`; refused on the CLI backend, exit 2) a run MUST check the file
  before it starts each window. When the file exists it starts no further window in this process, finishes the window in
  progress, appends one `paused` line with the next window to the checkpoint, records `pause` (`paused`, `restart_window`,
  `windows_done`) and exits 3 with `real.paused`.
- **FR-016**: `result.json` MUST carry `window_outcomes`: one entry per window of the song with `window`, `index`, `route`
  (`provider` or `offline`), `status` (`complete` or `missing`), `class`, `attempts`, `tool_calls` and `notes_added`. `class` is one of
  `accepted`, `rejected_answer`, `truncated`, `empty_timeout`, `refused`, `uncertain`, `paused`, `not_sent`, `loop_limit`,
  `conflict` and `provider_error`. `empty_timeout` is a timeout of this run without any answer text; `uncertain` is a request
  that an earlier process dispatched without a saved answer, or a connection lost after the dispatch.
- **FR-017**: `fullsong-summary --cells FILE --out FILE [--songs-root DIR]` MUST read a tab-separated list of `cell`, `route`
  and run folder, and write one row per listed cell with its status (`completed`, `partial`, `failed` or `unrun`), error,
  model, and file check (`ok`, `sha256_mismatch`, `missing_file`, `no_records`), plus per route the planned, run, completed
  and qualified counts and both rates over the planned cells. Qualified means completed, song kept and file check `ok`.
  It sends nothing and changes no run folder. Exit 0 when no check failed, 5 when one did, 2 on a bad list.
- **FR-018**: Repeating a command whose checkpoint holds every answer MUST rebuild and keep the song with 0 sends and the
  same `.mid` sha256.
- **FR-019**: A request MUST NOT be sent unless its lines are on disk: the checkpoint's dispatch line, the request log's
  dispatch line and, on a Claude API run, the spend file's dispatch line (the CLI tool loops: the checkpoint's and the
  request log's). Each line is written through to the disk and the write, the flush and the close are checked. When one of
  them fails, nothing is sent, the run exits 3 with `real.record_write` and the message names the file. A line is started on
  a new line when the file does not end with one. On loading, a checkpoint line that cannot be read MUST count as a request
  that may have been sent: the request it names, or every unanswered request that fits the readable part of a cut-off
  name, is uncertain and never sent again. The file formats do not change.
- **FR-020**: After an answer, a failed write of any record (the request log, the spend file, the saved answer, a `usage.tsv`
  row, the kept song, `result.json`) MUST NOT stop the other records from being tried. Then no further request is sent, the
  run exits 3 with `real.record_write` and the message names every file that could not be written. The same exit and message
  apply to every other record line of the tool (notes, cells, usage and CLI logs); a failed write is never silent. This
  covers every command of the tool, not only fullsong.
- **FR-021**: At the start of a run that can send to the Claude API (also a resume), when the budget journal exists, the run
  MUST compare it with the spend file, request by request. If they disagree it exits 3 with `budget.records_disagree`,
  gives both sums and changes nothing. A difference of at most 1 micro-USD per answered request is rounding. A request the
  provider refused for its rate or its credit counts 0 in the journal and its worst case in the spend file; that is not a
  difference. A missing spend file counts as 0, so a journal that holds any amount is then refused too: the caps never
  start again from 0. The journal's reservation line names the request as the spend file does. Lines written before this
  rule have no such name; they are compared as one sum, named `unlinked`.
- **FR-024**: A disagreement MUST NOT lock a person out. The message names the differing requests with both amounts, and
  the one command that settles them: `spend-total --spend-file FILE --reconcile-spend REQUEST`. It books the higher of the
  two amounts in both files, by lines added at the end that are marked as a correction; no line is rewritten or removed.
  It handles only the request that is named, contacts nobody, and changes nothing when that request does not differ (exit
  3). A run never corrects anything by itself. After a write failure the same command can be repeated. When the journal
  file is missing there is nothing to correct: the command says in one line that the next paid run starts a new journal
  from the spend file's sum, and changes nothing (exit 3). When the spend file is missing too, it says to check the path.
- **FR-025**: The settlement line of the budget journal MUST be written through to the disk, like the reservation line, so
  that a power cut does not make the two files differ when the answer was already recorded.
- **FR-026**: A failure after the answer has started MUST NOT count as "not sent". An error event inside a started stream
  that names an invalid request is such a failure: it is charged at its worst case and never sent again. A rate limit named
  there is not sent again automatically either. In every ledger
  (the spend file, the budget journal, the run's budget and the workspace's budget), reported usage is looked at before
  the question whether the request was sent. A rate or credit refusal costs 0 only when the provider answered with an
  HTTP error (400 or above).
- **FR-027**: Usage counts as reported only when the answer holds both the input and the output token count as integers of
  0 or more. Otherwise the cost is unknown and the worst case is charged. In a streamed answer only the closing message
  (`message_delta`) gives the output count; the count in the opening message is a first value and is never enough. A cache
  count that is left out, or is `null`, counts as 0, because the API says both when nothing was cached. A cache count that
  is there but is not an integer of 0 or more makes the whole usage not reported. The streamed and the plain answer follow
  the same rule.
- **FR-028**: The price of a model may hold only up to a prompt size (Claude Haiku 5.5: 100,000 tokens). A request whose
  upper estimate of the input is above that size MUST be refused before the send with `real.prompt_over_price_limit` and a
  message that gives both numbers.
- **FR-029**: A record file counts as written only after it was closed without an error. This covers every file the tool
  writes as a run or money record; a failure while closing is reported like any other failed write (FR-020).
- **FR-030**: When an answer has arrived and the workspace budget cannot record its cost, the answer MUST be returned and
  kept, and the request is never sent again by the program. The budget layer MUST remember the attempt id and the error code
  and make both readable. The places that use the layer show them: the provider chain and its outcome report (the studio
  shows a line in the status bar), `studio role run` (result field and warning), the campaign (the run stops) and the
  tool's resume result. Before the next send the layer tries only the recording again; that is safe to repeat, because a
  budget attempt that is already settled is never changed or charged twice. While it still fails, every send through this
  layer MUST be refused before anything goes out, with `budget.persistent_unsettled` and a sentence that names the attempt
  and the way out: make the song's workspace writable again and repeat the step, or start again.
- **FR-031**: After a restart the layer no longer holds the attempt. The workspace still does, as sent and without a
  result, so its worst case stays booked. The studio's recovery at opening marks it uncertain, still at its worst case;
  the recovery contacts nobody and sends nothing again. A command that does not run that recovery counts the same amount.
- **FR-032**: Three refusals MUST name the next step, on the screen and in the failure message. `real.record_write`: free
  disk space or make the file writable, then repeat the same command with the same checkpoint. `real.uncertain`: the
  window stays without an answer; asking again needs a new checkpoint and costs again. `real.prompt_over_price_limit`:
  shorten the prompt or choose another model.
- **FR-022**: A paid run of fullsong, bench or aisong (Claude API, not mock, not a dry run, not a preflight) MUST be
  refused without `--checkpoint` (exit 2, nothing done), because only the checkpoint keeps a paid request from being sent
  twice. The check comes before the authorization, the share and any file of the run. Local runs, mock runs and runs on
  the Claude Code command line stay as they are. bench and aisong were added on 2026-12-12 (lead's decision, reversible).
- **FR-023**: An answer cut off at the output limit MUST keep its request id in the records. An answered request whose
  `usage.tsv` row was lost MUST get its row on the next run in that folder from the request log's result line; a row that
  was cut off is followed by a complete one. An earlier `result.json` in the folder MUST be renamed with the next free
  number before the run starts.
- **FR-009**: Tests MUST use temporary folders, mock adapters, planted stops and planted checkpoints only (local Qwen as
  in FR-008), and MUST NOT touch the frozen bin-root, the freeze worktree, the reserve build, the MidiGenesis-out folders
  or out/r6-holdout.

### Key Entities

- **Settings line**: the first checkpoint line; the settings that define one fullsong cell.
- **Fullsong record**: `result.json`, its earlier fields plus the aisong `generation` and `final` blocks.
- **Kept song**: the `.mid`, project file and plan of one run, with its index row and sha256.
- **Tool-result log**: one row per tool call of a run, shared with MG-1147.
- **Records folder**: the raw window records, the merged song, the lineage records and their manifest (read by MG-1149).
- **Usage row**: one request's reserved bound and reported usage (read by MG-1153).
- **Pause receipt**: the checkpoint's `paused` line and the record's `pause` block.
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
- **SC-007**: In every mock run the tool-result rows equal the tool calls, per window and in total (US5).
- **SC-008**: 100% of exported notes have exactly one current lineage record, and the count of `unattributed` notes is 0 in
  the mock runs and 1 in the planted case (US6).
- **SC-009**: The number of usage rows equals the number of requests sent in 100% of the Claude mock runs, and 0 rows state a
  value the provider did not report (US7).
- **SC-010**: With the pause file present 0 requests start a new window, and a paused and continued run gives the same song
  hash as an uninterrupted one (US8).
- **SC-012**: With a planted write failure before the send, 0 requests are sent; with one after an answer, 0 further requests
  are sent, the run exits 3 and the message names the file. This holds for each of the checkpoint, the request log, the
  spend file, `usage.tsv`, the kept song and `result.json`.
- **SC-013**: With each planted difference (a lost result line, a reservation without a dispatch line, a missing spend file,
  an older unnamed line) the start is refused with 0 sends and unchanged files; after the named command both files hold the
  higher amount, every earlier byte is still there, and the next start is accepted.
- **SC-014**: With a planted failure of the workspace recording after an answer, the answer is returned unchanged, the next
  send is refused with 0 sends and names the attempt, and the booked amount is the worst case. Once the recording works
  again, the next send goes out and the first attempt holds its reported cost. A campaign stops after that answer.
- **SC-011**: The summary lists 100% of the planned cells and finds the planted changed byte (US9).

## Assumptions

- MG-1127 has landed (its mock window scripts, song cap, credit gate and replay by request hash); this feature only adds
  the settings line, the record blocks, the kept song and the qualification tests on top of it.
- The tool-turn bound, the brief id and the seed are MG-1133's options and have landed; without a brief the seed is null
  in the settings line and 0 in the kept song's file name (`<unit>_s0.mid`).
- MG-1149's checker reads its own small answer language from its fixtures. This feature supplies the product records under
  the agreed names; reading the product's answer documents is MG-1149's work, and so is its limit of 64 windows.
- A Claude Code CLI tool loop keeps its own cell records (MG-1215). Its answers and lineage are in `records/`, but its
  `wire.jsonl` has one row per loop, not per request, because the CLI does not expose its requests.
- The bound check itself is MG-1153's; this feature only writes its rows. The size tier is derived from the reported input
  (more than 200 000 input tokens is `long_context`), and no server-side tool is ever offered, so `fees` is `none`.
- Cache writes are counted as the 5-minute kind unless the provider reports a 1-hour share.
- The research hand-off b9 (research/paper) is the source for FS-C; its wording is not copied here.
- `real_validation` stays a test tool in `tests/tools/`; the edits are confined to the fullsong checkpoint and result
  writers, so the shared aisong and bench paths are not changed. The record builders are
  Qt-free core code so that they can be tested without a run.
