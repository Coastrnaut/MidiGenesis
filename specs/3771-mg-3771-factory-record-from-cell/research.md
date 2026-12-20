# Research: Factory record from-cell (MG-3771)

## R1: Reference mapping

- Decision: follow `MidiGenesis-tmp/f200/song-folders.sh` field by field (header, send data `{attempt first,
  user_sha256, system_sha256}`, result via `--attempt`, file copies, refusals), with three changes: run id, gate and
  times are recorded facts or marked fallbacks instead of silent defaults.
- Rationale: the script is what Music's F200 folders were built with; matching it keeps those records comparable.
- Alternatives: a new header layout (rejected: the version 2 schema is gated and used by post/deliver/notes).

## R2: Where the run id lives

- Decision: `run-id.json` (`mg.factory.run_id/1`, {run_id, created_utc}) written once by planRun for a new folder;
  copied into every attempt record.
- Rationale: run.json is hashed into the plan sha256 that consent approves and is compared on every later plan;
  changing it would alter plan hashes and risk `factory.mixed` on existing folders.
- Alternatives: a run_id key in run.json (rejected, above); deriving from the plan hash (rejected: changes when caps are
  re-planned; equal for two folders of the same plan).

## R3: Gated state of the build

- Decision: `--gate-ref TEXT` on run/rerun/interleave sets RunOptions::gateRef; attempt build.gated = !gateRef.empty().
- Rationale: a binary cannot know whether its commit passed a gate; the person (or the drop's README) names it.
- Alternatives: reading build-proto-LATEST.txt (rejected: a machine-local file outside the product).

## R4: Original times

- Decision: started_at_utc / ended_at_utc (already written by the runner since MG-3656) are the send and reply times;
  epoch fields or the current time are fallbacks, marked.
- Rationale: no runner change needed for new runs; appendEvent already takes a fixed utc (EventInput::utc).

## R5: Writing safely

- Decision: all reads and checks first, header validated in memory (validateHeader), then writes; on a write failure
  the song folder is removed when this call created it (it was absent or empty).
- Rationale: FR-011; a record is written once, so a half-written folder would block a retry.

## R6: Prompt re-assembly

- Decision: `findSheet(arm.sheet)` for built-in names, `sheetFromJson` of `<run>/../<sheet>` for a sheet file (must hash
  to sheet_sha256), then `assemblePrompt(sheet, briefFromJson(pool brief))`; compare user, system and brief sha256.
- Rationale: same check as the script's `factory prompt` call; sent-brief (amendment 007) arms re-assemble differently
  and are therefore refused, which is the safe outcome.
