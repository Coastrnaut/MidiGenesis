# Round 7 input: which experiment scripts are hardest to follow (research lead, 2026-12-06)

This is input for the Round 7 engineering item that comes from the owner direction relayed by the PM on 2026-12-06 evening EST:

> "the python experiments are too complex to follow, add more c++ code to simplify the python scripting, the experiments should be easy to understand from the python scripts, if that means adding more cli then do it"

Timing, owner's choice: "After runs of record (Recommended)", superseded on 2026-12-06 late evening EST by the owner direction relayed by the PM: "change of plans, i want to execute all of round 7 before running the freeze and experiments". The simplification now lands before MG-769. Nothing here changes Round 6 registrations, pre-run notes or runners. The document is docs only and creates no ids.

## Measured size at origin/main (2026-12-06)

| Script | Lines | Functions | Branches (if/for/while) | What makes it hard to follow | Candidate C++/CLI home |
|---|---|---|---|---|---|
| e02/analysis.py | 616 | 41 | 89 | It rewrites MGL plans itself to build the ablations (flat, looped, no_theme, no_register, section swaps), computes notes-only segmentation and the form score in Python (bar vectors, cosine), and runs a red-team loop. | `studio mgl ablate --kind flat|looped|...` and `studio analyze form-score`; the script would keep only arm loops and the paired test. |
| e06/analysis.py | 558 | 32 | 80 | It builds lock cases from note geometry (windows, sounding notes, far targets), applies edits through both CLI and MCP, and classifies refusals. | `studio lab lock-cases --plan` (case generation in C++) and one `studio do --batch` with refusal classes in its output. |
| e17/analysis.py | 539 | 29 | 76 | Seam rows, density per bar, overlap handling, realisation checks, MG-766 attribution, the exploratory variant DiD and strata, all in one file. | `studio analyze --all` already gives the seam block. Add `studio lab seam-table` (per-boundary rows with the realisation checks) and keep only the paired comparison in Python. |
| e29/analysis.py | 488 | 23 | 72 | It runs the arms, builds anytime AUC traces, stop rules, a re-run census, guards and the recorded stratum. | `studio lab repair-trace --arm L|O|R` emitting the trace, with `stats.py` computing the AUC difference. |
| e63/analysis.py | 380 | 21 | 45 | Brief attribute extraction, sealed-unit handling, a two-set bootstrap and a coverage table. | `studio lab attributes --brief` for the attribute verdicts; the bootstrap stays in `stats.py`. |
| e59/analysis.py | 379 | 16 | 52 | It writes SMF itself (VLQ encoding) to build the trivial controls. | `studio lab control --kind constant|arpeggio|random --like SONG` writing the SMF; no MIDI writer in Python. |
| e43/analysis.py | 368 | 19 | 50 | Level planting, signed rho per song, control metrics and the level-set freeze check. | `studio validity levels` already plants the levels. Add a rho summary output; the freeze check becomes a `studio lab check-set` command. |
| e57, e52, e31 | 299-349 | 14-17 | 34-55 | Recorded-plan loading and key reports. | Re-use the e63 attribute command and `studio theory key --batch`. |

Shared modules are the larger problem: evidence.py 4,085 lines, validity.py 3,846, stats.py 2,296, studio.py 1,995 (a generated client), run_experiment.py 1,428 and corpus.py 1,126. The statistics in `stats.py` are validated methods (MG-721) and should stay one reviewed module. `evidence.py` and `validity.py` mostly re-implement checks the CLI could run, so they are the best candidates to move into C++.

## Suggested order and target shape

1. Start with e02, e06, e17, e29 and e59: the largest scripts, and they build inputs (plans, cases, MIDI) in Python.
2. Target shape for every experiment script: about 50-120 lines, reading top to bottom as follows:
   - load the frozen entry and its inputs;
   - call the CLI once per arm, cell or batch;
   - compute the registered statistic with one `stats` call;
   - write `result.json` and `raw.json`.
   Input generation, music analysis and file formats live in C++.
3. Each new CLI command gets the normal CLI contract, catalog entry and tests. The scripts call it through the generated `studio.py` client.

## Equivalence condition (applies to every migrated experiment, before the freeze)

Before any old Python is removed, each migrated experiment is run old vs new on development, synthetic and planted inputs only (never registered evaluation inputs, the holdout or its backup). The checks:
- `result.json`, `raw.json`, stored songs and manifest input hashes are byte-identical, or within the `docs/lab/paper/v2/reproduction-rules.md` Track B tolerances where only floating-point order changes;
- the outcome category, sign, p, Holm input and not_estimable reasons match;
- the behaviours fixed in the deviation-log pre-run rows are pinned by tests.

Entry text is not edited: each moved function gets a row in `docs/lab/round6/experiments-path-map.md`. An entry whose new code is not proven equivalent is a logged deviation, and M-4 applies to it. The full conditions are in the deviation-log pre-run row of 2026-12-06 on M-4.
