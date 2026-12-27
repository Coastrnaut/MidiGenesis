# Research: MG-4124

## Refute first (read at the branch tip, 2026-12-22)

- src/orchestration/autonomy/autonomy_loop.cpp:775 ends a run `satisfied` and :777 `plan_faults_only` before the first
  `selector.select` (:895). Stop rules (:774), a closed session (:770) and refused repairs (:804) end it the same way.
- src/cli/studio/studio_auto.cpp:487-501 lists `archive.lastReport().entries`, which only ArchiveSelector::select fills
  (src/orchestration/autonomy/autonomy_select.cpp:259). Real.
- `best` (autonomy_loop.cpp:530, :741) points at the staged draft song once iteration 0 is staged; it is the song the run
  kept (finish() reports it as the final revision, :618-620).

## Runs on the gated base programs (fb5dd0b012)

- `midigenesis_ws import tests/fixtures/album/01_ignition.mgl --into p`, then `studio auto run --project p --provider
  offline --plan tests/fixtures/album/01_ignition.mgl --novelty-guard on --stop {"max_iterations":2} --seed 1 --clock
  2026-01-01T00:00:00Z --json`: exit 0, outcome `satisfied`, iterations 0, `archive: []`,
  `selection_decided_by_novelty` false, final revision r1-e90158f3881a… (AC-1 shown).
- Tie script (plan: the MG-758 loop fixture with KEYS `comp_broken`; repair: the same with KEYS `comp_block`; located
  fault BASS max_pitch 40 in bars 1..4, so both songs fail the same check by the same amount), `--stop
  {"max_iterations":1}`:
  - on: final r1-7345b… (the repair), `selection_decided_by_novelty` true, rows (7/8, 0.12069, novelty 0.6364, decided
    true) and (7/8, 0.12069, 0.4068, false).
  - off: final r1-5d5d2… (the first song), decided false, the same two rows without novelty.
  Earlier tries (scratch only): with the fault on KEYS, a KEYS engine change moves the deviation (0.1136 to 0.1154), so
  no tie; chord orders and bass engines tie but keep novelty 0.6364 (the melody is the KEYS top line, analyze
  `melodySource` fallback).

## Decisions

- **Where**: a `finished(kept)` call on the selector interface at the end of every run that staged a song, default
  nothing. The archive selector builds the archive of that one song only when it has built none (no selection ran), so
  a run with selections keeps today's rows. Alternative: build the row in studio_auto.cpp from the run result; rejected,
  because the result has no song to measure and the row would be computed a second way (FR-003).
- **What the row means**: an archive of one song, so its fields mean what they mean in a built archive; a song the
  archive's recurrence guard rejects gives no row there, and so none here.
- **AC-3**: MG-2718/MG-3885 pending, no spec, no code; no measure is added (spec Background 3).
