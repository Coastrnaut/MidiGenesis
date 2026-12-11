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
- Decision: `g_songs.keep(variant, briefId or "fullsong", 0, model, finalScore, planText)` (fullsong has no seed option); the plan text is the
  concatenated accepted window MGL in window order.
- Rationale: same folder, index and no-overwrite rules as aisong and bench (owner 2026-12-05).

## R7 Local Qwen qualification in CTest
- Decision: `fullsong.fsc_qualify_local` is registered but exits with skip code 77 unless the environment variable
  `MG1134_LOCAL_QUALIFY=1` is set and a loopback server answers `GET /v1/models`; with the variable set and no server it
  also skips (77). The operator runs it once by hand (quickstart) and records the log as evidence.
- Rationale: gates and agents must never drive a local model that research or the MIDI lane may be using (research
  section: in-flight LM Studio runs are left alone); the test tool's real-provider runs are not run by CTest by default.
- Alternatives: probe on every CTest run (would load LM Studio during gates; rejected).

## R8 Planted stop
- Decision: extend the existing `--kill-send N --kill-ms M` hook (aisong/bench) to fullsong, accepted only with
  `--mock yes`; plus MG-1127's `window_uncertain` script. No new option.
