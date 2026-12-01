# Data model: MG-375 Full song workflow

No migration. Stored per run: the skeleton draft (`song/plan-<seq>`); per batch the MG-373 merged draft
(`parallel/batch-<seq>`) as the stage's durable result (per-window MG-363 candidates are stored only for conflicting
results: `ParallelOptions::storeJobCandidates = false`, so a 140-window run does not store 140 full-song versions);
the MG-374 critique records and candidates; nothing on main until the person approves the final draft.

| Stage | Tracks (task kind) | Batches | Depends on |
|---|---|---|---|
| plan | skeleton (analysis only) | - | - |
| foundation | piano (harmony), lead (motif) | even, odd windows | plan |
| rhythm | bass (bass), drums (rhythm) | even, odd | foundation (piano window of the same bars) |
| orchestration | strings, pad, arpeggio (orchestration) | even, odd | foundation |
| review | MG-374 critique (critiqueRounds) | - | orchestration |

Window: 8 bars inside one section (sections 16/32/32/16/48/16 -> 20 windows per track, 140 tasks). Key
`<track>@<from>-<to>` (lower-case track name).

Report JSON (`mg.fullsong.report/1`): variant, mock, real_run, stages[], final {branch, revision, hash}, tracks,
bars, seconds, section_bars, notes_outside_window, clipped_notes, calls, tool_calls, repair_turns, tokens,
cost_estimate_micros (illustrative: 1 micro-unit per token), metrics {id: value}, critique_stop, basis.
Comparison (`mg.fullsong.compare/1`): variants, mock, metric_deltas {id: b - a}, calls/tool_calls/repair_turns/tokens/
cost deltas, statement that mock numbers describe the scripts, not models.
