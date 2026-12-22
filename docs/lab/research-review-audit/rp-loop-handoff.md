# Handoff to engineering from the ledger review of 2026-12-22

All findings come from reading `origin/main` 39b9708eaf; nothing was built or run. "Lead read it" means the research
lead also read the code lines. Each task's full text, acceptance and planted failure is in the named report. "No id"
rests on word searches of the ledger, so please check before allocating one.

## Wrong results a user can meet

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 1 | Instrument words match inside other words: "C sharp minor" contains "arp", so an arpeggio part is added and preset piano or chord parts can drop out | `src/ai/ai.cpp:762-763` | `rp-loop-e.md` T3 | yes |
| 2 | A key given only in the request text is replaced by the AI plan's key without a note; tempo and metre are compared, key is not | `src/orchestration/llm_song_plan.cpp:716` | `rp-loop-e.md` T2 | yes |
| 3 | The plan prompt tells the AI that FOLLOW and VARIATION have no effect; the compiler realises VARIATION and FOLLOW HARMONY | `src/orchestration/prompt_kit.cpp:55-58, 220`; `src/mgl/compiler.cpp:813, 987` | `rp-loop-i.md` E4 | yes |
| 4 | Clashes between parallel parts are computed, but the full-song compose drops the list | `src/orchestration/full_song_workflow.cpp:717` | `rp-loop-d.md` E1 | no |
| 4b | Swing can move an upbeat grace note past its main note (tick 320 against 300, by arithmetic) | `src/generators/rhythm_arrangement.cpp:63`; `melody.cpp:454-463` | `rp-loop-g.md` | no |
| 4c | A song refined over MCP cannot be committed: neither `song.propose` nor `workspace.revise_song` takes the candidate that `evolve.refine_keep` stores | `src/mcp/tools/evolution_tools.cpp:948` | `rp-loop-h.md` | no |

## Checks that can mislead

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 5 | A campaign candidate that loses its melody metrics is not flagged, and the composite then reweights without them, so its score can rise | `src/evolution/campaign_guards.cpp:81-93`; `src/analysis/analysis.cpp:911-923` | `rp-loop-b.md` T2 | yes |
| 6 | The motif finder needs one constant pitch shift, so it misses returns moved along the scale, which our own motif tool writes | `src/analysis/metric_development.cpp:315, 365` | `rp-loop-f.md` | yes |
| 7 | An immediate repeat of a loop counts as a return of the hook, and no chance rate is shown | `src/analysis/hook_recurrence.cpp:517-526` | `rp-loop-f.md` | yes |
| 8 | The revision loop forgets resolved findings between steps | `src/orchestration/durable_critique.cpp:337-341` | `rp-loop-c.md` T1 (fits MG-2379) | no |
| 9 | `studio analyze --composite` and legacy `analyze` can give two composite scores for one song, but the help calls them equal | `src/cli/studio/studio_album_export.cpp:600, 1407, 1443`; `src/cli/main.cpp:985, 1096` | `rp-loop-a.md` | help text only |
| 10 | Six metrics give a normal-looking value when there is nothing to measure | `src/analysis/analysis.cpp:351, 372, 470, 477, 504, 509` | `rp-loop-a.md`; only `longform.energy_arc_fit` has an id (MG-1105) | partly |
| 11 | A plan inside a code fence counts as a failed plan in the comparison benchmark, and wrapping is never counted | `src/evolution/comparative_benchmark.cpp:527-543` | `rp-loop-h.md` | no |
| 12 | MIDI hashes are stored without the export version, so a later exporter change looks like a changed song | `src/orchestration/factory_post.cpp:496`; `comparative_benchmark.cpp:860`; `src/cli/main.cpp:2852` | `rp-loop-h.md` | no |

Items 6, 7 and 10 are read by locked scores or reports. A changed result needs a new metric version (`@2`).

## Finished parts nobody can reach

The declared-scope check for agent saves, form inference, theme search, the engine rule report, the finished-song check
and the hard/soft rule report have no caller, or only a test, outside their own files (`rp-loop-d.md`, `rp-loop-e.md`,
`rp-loop-f.md`, `rp-guides-limits.md`).

## Rulings

- **MG-1140, loudness.** New listening packets match A and B by ITU-R BS.1770-5 integrated loudness and also log the RMS
  level. Packets already made keep their recorded RMS matching and are not redrawn; the manuscript's RMS sentences describe those.
- **MG-2015 AC-5 against MG-2016 AC-1.** Settle before building either. Research proposes: a revision is refused when a
  locked or stated fact breaks; a drop in any other metric is reported and does not refuse it.
- **Guides.** Exact old and new text for the out-of-date guide sentences is in `rp-guides-limits.tsv`.
- **Track roles in MIDI (E64).** All 39 metrics that E64 marked invalid moved only on the first export of a plan, mostly
  because the file loses track roles. `--song-marks` keeps them but is off by default. Research tested this on 2026-12-22
  (`e64-cause-check.md`): with marks, none of the 39 moved in 22 of 24 songs. Request: when a song goes back into
  MidiGenesis, keep the roles by default, or say on import that roles were guessed. The other two songs have overlapping
  notes of one pitch on a track; the export should report how many note lengths that changes.
- **Ledger lag.** These ids have code and tests on main but are still pending: MG-1233, 1263, 1270, 1400, 1409, 2072,
  3436 and 3496. The agents did not check every clause.
