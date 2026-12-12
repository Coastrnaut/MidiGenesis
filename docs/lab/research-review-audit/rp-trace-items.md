# RP-419, RP-300 and RP-334: state of each item (2026-12-12)

Paper and argument-node changes wait in [rp-trace-patches.tsv](rp-trace-patches.tsv); they are not applied yet.
Product changes named below are requests for engineering.

## RP-419: every reported result traces to source, build, command and settings

Proposed status: **partial**. Evidence: "All 35 offline entries and every scoring and statistics step of RP-031 trace to
stored bytes (record-trace.md, MidiGenesis-out 7f0a854c2). Open: no program hash or key label per call for 71 paid lines, the
stage 1 arm C scripts are not stored, and X6/X7 analyze runs were never logged."

| Finding | State | What was checked |
|---|---|---|
| i47 | Done now | All 46 release files and the build record are stored and match. The freeze-env file is stored; its hash was not compared with the freeze record |
| i43207 | Open | RC1 results have commit, command and hashes. Older lab results were not checked |
| i43336 | Partly done | The trace hashes committed bytes at one results commit, and the results repository turns off line-end changes. The paper repository sets no line-end rule for the registered study files, so a Windows checkout can give other hashes (one hash in sheet 7.1 was such a form; corrected) |
| i43516 | Open, cannot be repaired | Met from supplement line R-1 on. The 71 paid lines of RP-031 have no program hash or key label per call; disclosed |
| i7444 | Open | Product change. No RC1 result uses a local model. The technical report already says which settings are missing |
| i41335 | Open, cannot be repaired | The X4 harness and the X8 analysis were committed after their runs; disclosed in the manuscript |
| i42410 | Open, cannot be repaired | 360 X6/X7 analyze runs are not logged; disclosed. RP-031 logs every scoring call |
| i42359 | Done before | `rp031-stage1-commands.md` names the folder of every stage 1 line |
| i10702 | Partly done | Both stage 2 scripts are stored. The two stage 1 arm C scripts and `custody.py` are not (record-trace.md section 2.1) |
| i41106 | Done before, by narrowing | No deposit and no persistent id. The papers say that outside readers cannot yet re-execute the study |
| i41109, i7792 | Done before | Technical report section 11 states the agreement of CI and local hashes |
| i7587 | Partly done | The technical report gives the counts and says the gate logs are not committed. `experiments.md` line 1270 records that the ledger cites the earlier gate run |

Numbers derived again from the stored files: 41 values, all equal to the stored ones. They cover 11 reason families, five
further checks and the three RP-031 tests. The bootstrap intervals were not derived again.

## RP-300: RC1 disclosure register and fill sheets

Proposed status: **done**. Evidence: "Register covers 42 of 42 entries with E10, E15 and E59 rated Yes; sheet codes match it;
all 35 result files match their hashes; the paid sheets are filled from files that match theirs (record-trace.md section 4)."

| Finding | State | What was checked |
|---|---|---|
| i42304, c82 | Done now | All 42 entries have caveats, source, limitation sentence and flip rating. The lines added after the runs are in a separate section 7, so the text written before the results is unchanged |
| R-IDEA-8050#e5 | Done now | Caveat codes and flip ratings of 42 of 42 sheets match the register |
| R-IDEA-8078#e5, c100 | Done now | Every filled sheet names a result file that matches its hash. Sheet values were searched for in those files; that a value sits in the right field was not proved for each one |

Still open, and stated in the sheets:
- Supplement blocks R-2 to R-6: adherence scores are stored, but no table was made. Their sheet gives counts and cost only.
- E10 and E59: the registered guard check was never computed, so no direction is read from them.

## RP-334: plan format, staging and brief extraction

Proposed status: **partial**. Evidence: "E02 compares full with flat plans (shift 0.5 [0.25, 0.5], 24 briefs, exploratory; the
flat arm can only score 0) and E42 measures the offline parser on briefs with known targets. Draft-then-encode, staged
briefs and extraction by a model were not run."

| Finding | State | What was checked |
|---|---|---|
| i42231, i21658, i21912 | Open, not run | No recorded arm drafts first and encodes later. Needs the owner's answer to Q-B in `specs/rp-240-plan-vs-direct-notes/status.md` |
| i6548, i7142 | Partly done | E02 is the only comparison. 14 of 24 full plans score above 0; the flat plan cannot. The plans were written in an agent session, not by the recorded Claude version. A flat arm that can score and an explicit-arrangement arm were not run. Three patch rows correct the text that calls the question untested |
| i42232 | Open, not run | No staged-brief arm. The study has ended; the product request is MG-3436 |
| i42230 | Open | Belongs to E29, which compares repair with a new draw; that part is not estimable |
| i22617 | Closed, out of scope | Needs people who correct plans, and the project runs no participant study |
| i23806 | Partly done | Counted again from E42's `pairs.json`, table below. Extraction by a model is not measured |
| CX015-0008 | Open, not run | One merged song against a split by section. Kept as an idea; it needs no paid call |

Offline parser in E42, 240 paraphrases of 24 briefs, when the brief states the target:

| Target | Correct | Stated | Otherwise |
|---|---|---|---|
| Tempo | 240 | 240 | - |
| Key | 240 | 240 | - |
| Metre | 183 | 240 | 57 fell back to the default |
| Genre | 130 | 210 | 50 wrong, 30 fell back to the default |
| Section count | 30 | 80 | 50 fell back to the default |
| Section names | 0 | 80 | 80 fell back to the default |
| Length in bars | 0 | 160 | 160 fell back to the default |

In 67 of 240 pairs every stated target among tempo, metre, key, length and section count is right. The paraphrases were
written by the project, and they are clustered in 24 briefs.

The arms of RP-031 are not a test of plan format: they differ in tools, repair and number of drafts, not in how the plan
is written.
