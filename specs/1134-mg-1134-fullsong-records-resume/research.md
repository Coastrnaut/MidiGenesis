# Research: FS-C fullsong records and resume

## R1 Where the settings line lives
- Decision: the first line of the existing checkpoint JSONL, `{"event":"settings","schema":"mg.fullsong_checkpoint/1",...}`.
- Rationale: one file is the cell's state; the loader already skips unknown events, so aisong and bench readers ignore it.
- Alternatives: a side file `<checkpoint>.settings.json` (two files can drift or be copied apart; rejected).

## R2 When the settings are checked
- Decision: right after option parsing and before the workspace, chain, ledger or song folder is touched; the file is
  opened read-only for the check, and the line is written (append + flush) only when the file is new or empty.
- Rationale: FR-002 needs a refusal with no side effect; MG-1127's FR-006 already places option refusals there.
- Alternatives: checking in `makeCheckpoint` (runs after the workspace is prepared; rejected).

## R3 Canonical values
- Decision: every value as text: USD with 6 fraction digits, integers in decimal, flags `yes`/`no`, absent values
  `null`; system suffix and brief as sha256 of their bytes; budget profile by its existing sha256.
- Rationale: byte comparison is exact and readable; no floating comparison.

## R4 Aisong field list
- Decision: the field list is read from the aisong writer (`generation.status|provider_calls|tool_calls|usage|error`,
  `final.revision|score_hash|metrics|song_kept|songs_folder`) and pinned in `tests/fixtures/mg1134/aisong-fields.json`;
  the test checks both an aisong mock record and a fullsong mock record against it, so a later aisong rename fails the
  test instead of drifting silently. `generation.replayed` and `generation.uncertain` are fullsong additions (aisong
  reports them under `checkpoint`; both stay).
- Alternatives: copying aisong's writer into a shared function (touches the aisong path, which is not in scope).

## R5 Status mapping
- Decision: `completed` (all windows accepted, not halted), `partial` (a committed song and a failed window or halt),
  `failed` (no commit), the same three words aisong uses for its session status.

## R6 Kept song identity
- Decision: `g_songs.keep(variant, briefId or "fullsong", study seed or 0, model, finalScore, planText)`; the plan text is the
  accepted window answers in window order, one JSON document per line (the answers are note documents, not MGL).
- Rationale: same folder, index and no-overwrite rules as aisong and bench (owner 2026-12-05).

## R7 Local Qwen qualification in CTest
- Decision: `fullsong.fsc_qualify_local` is registered but exits with skip code 77 unless the environment variable
  `MG1134_LOCAL_QUALIFY=1` is set and a loopback server answers `GET /v1/models`; with the variable set and no server it
  also skips (77). The operator runs it once by hand (quickstart) and records the log as evidence.
- Rationale: gates and agents must never drive a local model that research or the MIDI lane may be using (research
  section: in-flight LM Studio runs are left alone); the test tool's real-provider runs are not run by CTest by default.
- Alternatives: probe on every CTest run (would load LM Studio during gates; rejected).

## R8 Planted stop
- Decision: give fullsong the `--kill-send N --kill-ms M` hook that `resume` has, accepted only with `--mock yes` and
  `--checkpoint`; plus MG-1127's `window_uncertain` script. `resume` starts a timer thread at the send; on a mock run the
  answer is immediate, so a timer would race. On fullsong the hook therefore runs on the sending thread: M = 0 after the
  answer line is written, M > 0 after the dispatch line and before the send.
- The process really ends, so the test starts a child (`fsc_run_child`, mock commands only) through the merged test binary,
  as MG-339's crash tests do.

## R9 Where a window's answer is seen
- Decision: the workflow reports per window its attempts (answer text, issue codes, failure code) and its batch outcome in
  `FullSongReport::windows`; `toJson` is unchanged, so the CLI, MCP and the existing goldens are not affected.
- Rationale: only the workflow knows which answer passed the checks and was merged, on every route (plain, tool loop, GEN,
  CLI).
- Alternatives: rebuilding acceptance in the test tool by re-running ingestion (a second judge that can disagree; rejected).

## R10 Request ids and wire rows
- Decision: a recorder around the request path notes window, provider request id, sha256 of the answer text, stop reason,
  usage, time and whether the checkpoint served it. An accepted answer takes the id of the latest recorder row of its
  window with the same text hash. An empty provider id becomes `local-<n>`.
- Alternatives: adding the id to the tool-loop result (touches every route for one reader; rejected).

## R11 One tool-result log
- Decision: `appendToolResultRow(log, json)` is the only function that writes the log; MG-1147's `appendReceipt` calls it.
  Its keep bound `kGenReceiptKeepBytes` becomes an alias of `kToolResultKeepBytes` (4096, unchanged).
- On start an existing log is renamed (`tool-results-1.jsonl`, ...). Without this a resumed GEN run counts the rows of both
  processes and fails its own receipt count.

## R12 Lineage by consumption
- Decision: every merged answer and every engine window puts its notes into a pool keyed by track, start, duration, pitch
  and velocity, in plan order; every final note takes one entry. Nothing left in the pool means `unattributed`.
- A pooled note becomes `model_selected_tool` when a delivered result of the same window attempt offers the identical note
  (q10-rule-v2 section 2, copy-through); the latest such result is named.
- The exported tuple comes from the exporter's own rewrite report, so a shortened note has its exported end.
- `deterministic_expansion` and `silent_fallback` are in the vocabulary but fullsong never produces them: its answers list
  explicit notes, and a failed window stays empty and is reported as missing.

## R13 Usage rows
- Decision: the wire guard calls an optional callback after each result with the reserved micro-USD and the usage; the row
  is built in core. `bound_version` is `wire-worst/1` (estimated input plus 400 tokens at the higher input rate, plus the
  output limit). `priority_tier` and `batch_tier` are `none` when the reported service tier is another value.
- `TokenUsage` gains `cacheCreation1hInputTokens` and `serviceTier`, read when the API reports them. The tier text is
  matched against `standard`, `priority` and `batch`; anything else is not stored and counts as not reported.

## R14 Pause
- Decision: the check sits in the replay layer at the first real send of a window: replayed answers are free, a window that
  already sent in this process may finish, and the first hit latches for the process. The refusal is made before the
  dispatch line, so the window is simply unsent on the next run.
- Alternatives: stopping the wire guard (it would also stop the window in progress; rejected).

## R15 Batch summary
- Decision: a separate command with its own strict option row (`cells`, `out`, `songs-root`), like `gen-replay`: no share,
  key, provider or mock option. It reads `result.json` and `records/manifest.json` of each listed run folder.
