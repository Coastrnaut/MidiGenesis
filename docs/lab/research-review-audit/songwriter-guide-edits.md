# Edits to docs/lab/songwriter-guide.md (2026-12-09)

Source: `songwriter-guide-review.md` in this folder (24 fixes). Each fix used the review's replacement text, matched
on the old text. Before each fix its evidence was re-checked with `git grep` or a read of the cited line. No binary
was run.

Result: 23 applied, 1 skipped.

| Fix | Result | Check and reason |
|---|---|---|
| R1 | applied | CLAUDE.md says Round 5 MG-612..643 is complete (32/32). |
| R2 | applied | `docs/mgl` has no model-reference.md; `docs/lab/reference/mgl/model-reference.md` and `docs/mgl/grammar.md` exist. |
| S1 | applied | `docs/mgl/grammar.md`: ENERGY ramp (MG-894), TENSION, VOICING `mgl.compile.no_effect`, CADENCE, DEVELOPMENT and VARIATION lines confirmed. |
| S2 | applied | `grammar.md` FOLLOW HARMONY [name [SNAP|TRANSPOSE]] and the example with `FOLLOW HARMONY main SNAP` confirmed. |
| S3 | applied | `src/cli/main.cpp:297-336` writes `melodySource`, `melodyChordFit`, `hardGatePassed`, `hardGateReasons`. |
| S4 | applied | `src/generators/melody.cpp:56` defines `chord_snap`; `phrase_architecture.cpp:308,520` reads it. |
| S5 | applied | `src/generators/melody_search.cpp:565-575` MG-621 fold for 3/4, phrase_bars 3; `params/REPORT.md:71,116` lab failure. |
| S6 | applied | `grammar.md`: `IN <section> { ... }` overrides the theme; example `IN CHORUS { THEME HOOK }`. The line 62-63 half is covered by S7. |
| S7 | applied | `src/analysis/metric_interval.cpp`: Lead tracks, then theme tracks, then highest track. |
| S8 | applied | `src/analysis/analysis.cpp:27-47` uses `instrumentForTrack(role, program)` with `RangeSource::Program`; `main.cpp:336` MG-618 reasons. |
| S9 | applied | `analysis.cpp:720-732`: every catalogued preset has a profile, otherwise the progressive_trance default with a note; `basis` derived or neutral; only `song.cpp:345` sets the preset. |
| S10 | applied | `src/mgl/compiler.cpp:523,540` tags THEME notes; `metric_registry.cpp:169` MG-615 definition. |
| S11 | skipped | Evidence does not hold in full. The alias table (MG-634) is confirmed, but the replacement says "the rest of the text is not used". `cmdGenerate` and `requestFrom` (`src/cli/main.cpp:133-136,207-220`) also run the offline prompt planner and use a stated key and tempo from the prompt (MG-064 fix). The old line stays; a corrected text should mention genre, key and tempo. |
| S12 | applied | `accompaniment_textures.cpp:26` (`accompaniment.infeasible`, 24), `groove_algorithms.cpp:34` (`groove.infeasible`, 24), `rhythm_arrangement.cpp:208,343` (`gen.bad_range`, below 12). |
| U1 | applied | `songs/TRIAL.md:7-8` and `engine-cookbook.md:5`: nobody has listened. |
| U2 | applied | `engine-cookbook.md:12-14` (score definition) and `:25` (+0.06 to +0.19). |
| U3 | applied | `engine-cookbook.md:22,39`: heuristic target bands, not calibrated. |
| U4 | applied | `songs/TRIAL.md:30`: the sub-rules rest on chord fit. |
| U5 | applied | No lab measurement of lift; `songs/TRIAL.md:43` is the open listening questions. |
| U6 | applied | `engine-cookbook.md:66,76,101`: failures by seed in Round 5 runs. |
| F1 | applied | `src/analysis/brief_adherence.cpp:716-733` notes-only verdict, pitch-class-set rule for modes; `rev12-construct-checks.md:99-121` empty and flat cases pass C major. Added to the traps after the generate line (S11 kept that line). |
| F2 | applied | `paper/v2/rp031-stage1-commands.md:232-234` (6/6 `tool.loop_limit`); `src/ai/toolloop.cpp:66,190` and `toolloop.h:52` (default 8, range 1-32). Text is the C1 "Tool budget" bullet. |
| F3 | applied | `analysis.cpp:734-750` (C_W); `lab_commands.cpp:427-428` and `ranking.cpp:120-139` (C_F); `rev12-construct-checks.md:25-40` names the four metrics. |
| C1 | applied | `docs/guides/ai-composer.md:11-14,24-29,39`: no contact until accepted, recorded consent, announced fallback, no automatic switch, no automatic resend, budgets. `docs/mcp/README.md`: `midigenesis_mcp`, `--root`, `--grant candidate.write`. Tool names found in `src/mcp/mgl_tools.cpp`, `authoring_tools.cpp:211` (needs `candidate.write`) and `evaluation_tools.cpp`. Inserted after step 5 of the loop. |

- S11, applied by the research lead after the agent skipped it. The corrected text says `--prompt` runs the offline
  planner, never a model. A genre word from the alias table picks the preset, and a stated key and tempo are used.
  Anything not stated gets an announced default. Evidence: src/cli/main.cpp:133-136 and 207-220.
