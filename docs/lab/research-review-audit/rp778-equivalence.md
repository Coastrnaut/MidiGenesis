# RP-778: does the C++ analysis give the same numbers as the earlier Python?

Research lead, 2026-12-23. Plan written 04:26 EST, before any run. Source of the question: MG-1903, AC-1 (removed there as a
research task). Scripts: `rp778/extract.py` (old files from Git), `rp778/equiv75.py` (runs and comparison). Work folder, not in the
repository: `C:/GIT/MidiGenesis-tmp/research-r/chk-r75`.

## 1. Plan

**How it works.** The old Python analysis and the C++ analysis (`mg_evidence entry analyze`, called by today's step list) read
the same replies. A real studio call is made once and kept; the side that comes second gets the kept bytes. So a difference can
only come from the analysis. This does not test the studio itself, and a sample of calls is made again to see whether it is
deterministic.

**New side in every case:** step list at 1996e5c352 with `check-1996e5c352/bin` (`mg_evidence`, `midigenesis_ws`).

| Case | Compared | Old side | Input, and does it exist | One planted difference |
|---|---|---|---|---|
| E04, full development run | result, exclusions, call list, `cases.json`: 24 songs x 7 changes x 4 sizes = 672 cases and 336 negatives | `e04/analysis.py` at 99dda71f1e | nine development songs under the 24 study names, the committed seeds; all exist. The regenerated recorded plans (negatives of source c) are not in this folder, so that part gives its "absent" reason on both sides | one motif search finds nothing |
| E17, seam table (T015) | each record: old Python, C++ (`entry step --step records`), and `studio lab seam-table`; also the whole result | `e17/analysis.py` at d95a6d4e2a | nine development songs, the five registered seeds, two engine modes = 90 records; exist | the cadence of one section end |
| E44, 480 rows in 24 groups | result, exclusions, `realisations.json`, `matrix.json`; 10,000 resamples, 1,000 shuffles | `e44/analysis.py` at dfef02cdba | planted replies, made as in the old test: independent, copied, partly unknown and constant columns; one family equal to another | one value of one row |
| E50, full run on the small set S | result, exclusions, checks, `items.json`, `per-code.json`, `raw.json`; every error code, 10,000 resamples | `e50/analysis.py` at 19d282eb1d | three development songs (pop, rock, trap), the product's own mechanical repairer; exist | one repair result turned round |
| E51, planted agreement cases | result, `per-rule.json`, `disagreements.json`; 10,000 resamples | `e51/analysis.py` at ec7de4f1dc | development passages with planted labels: a rule with no pairs, a rule both sides always flag, a rule neither flags, a rule with one miss | one finding of the product removed |

**Tolerance: none.** A number is equal only when it is the same double; text only when it is the same text; files are compared
byte by byte. The port claims this ("exact on floats") in its own records, so any looser limit would hide a broken claim. The size
of a difference is reported, so that rounding (below 1e-12) can be told from a real change. The block `overrides` (the C++ side
names the test settings) and the extra call `corpus read` are left out, as declared in the port's records.

**Counts as different:** any unequal value, a value only one side has, a call only one side makes, or a failure on one side only.
**The comparison itself is trusted only if it reports the planted difference.**

**Expected time.** E04 about 3,700 real calls; E50 about 1,500; E17 360; E44 and E51 none. About 0.1 to 0.2 seconds a call, so
30 minutes in all, in slices under two minutes, at most two processes.

**Already known before the run (this corrects the question).** Two of the five were run once by hand on 2026-12-08, after the
note in MG-1903's source: T015 on 20 records (`docs/lab/engineering/rounds/round7/equivalence/e17.md`) and the full E50 run with
200 resamples (`e50.md`, same folder). Both are recorded as identical. Here they are repeated on more records and with the
registered 10,000 resamples.

**What it can say about the printed results.** The runs of record used the frozen build 3190b5597e. The five analysis files differ from
the build tested here only in comments, and in where E17 looks for the strategy catalogue (`git diff 3190b5597e 1996e5c352`).

*Correction, 04:33 EST, after the first case ran.* This page first said that the statistics files were only moved. They also
have one change these cases use: MG-1048 (3c6f3f6cc2, 2026-12-10) made the limits of the Wilson interval exactly 0 and 1 when
none or all cases succeed, in C++ and in Python. A third side, `oldstats`, was added for this: the old analysis with today's
`stats.py`. The Python bootstraps were also made resumable; they draw the same resamples.
