# Research: MG-1137

## R1 Selector form
- Decision: `--album-run N` on `auto log` (research b63 P1), exclusive with `--run`.
- Alternatives: `auto album` returning an id `auto log --run` accepts (mixes two numbering spaces; `--run 1` would
  become ambiguous when both a song and an album run 1 exist, A6).

## R2 Session lookup
- Decision: a lookup by branch name: `auto-album/run-N` snapshot -> branch id -> the autonomous session on it (the
  rule `sessionOfRun` uses for `auto/run-N`). Unknown: `orch.auto.run_unknown` "no autonomous album run N
  (auto-album/run-N) in this workspace".

## R3 Parameter schema
- Decision: `run` leaves `required`; the handler enforces exactly one of `run`/`album_run` (exit 2
  `studio.usage.run`). The other inspection commands keep `kRunOnlyParams` with `run` required.

## R4 Result run number
- Decision: `AlbumRun::run` set from the run number; `toJson` writes it after `schema`'s members (key order is by the
  JSON object). `log_run` stays; its schema description says it is a decision-log index.
