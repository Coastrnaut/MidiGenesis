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

## 2. Result (runs 04:24 to 05:14 EST)

**All five cases ran in full. The port is faithful in all five.** In E17, E44 and E50 every value is the same double and every file
the same bytes. In E04 and E51 only limits of the Wilson interval differ, in the last digit, because of one known later
change (MG-1048), not because of the port. No printed result changes.

| Case | Size | Values compared in the result (numbers) | Equal | Different | Largest difference | Files | Verdict |
|---|---|---|---|---|---|---|---|
| E04, full development run | 672 cases, 336 negatives, 3,697 calls, 10,000 resamples | 500 (429) | 498 | 2 | 1.1e-16 | `cases.json` equal | **different in 2 Wilson limits, explained**; otherwise same |
| E17, seam table (T015) | 90 records | 19,944 (16,294) | 19,944 | 0 | 0 | - | **same**: old Python = C++ = `lab seam-table` |
| E17, whole result | 9 songs, 8 of them scored; 271 calls | 1,945 (982) | 1,945 | 0 | 0 | `raw.json` equal | **same** |
| E44, planted | 480 rows, 24 groups, 10,000 resamples, 1,000 shuffles | 2,303 (845) | 2,303 | 0 | 0 | both equal | **same** |
| E50, full on S | 88 codes, 265 items, 1,623 calls, 10,000 resamples | 260 (110) | 260 | 0 | 0 | all three equal | **same** |
| E51, planted agreement | 219 calls, 10,000 resamples | 756 (297) | 752 | 4 | 1.1e-16 | `disagreements.json` equal; `per-rule.json` differs in Wilson limits | **different in Wilson limits, explained**; kappa same |
| E51, whole development split with real replies (extra, not asked) | 307 calls, nine songs | 1,022 (425) | 1,006 | 16 | 1.1e-16 | as above | as above |

The exclusions, the check lines and the list of calls were equal in every case.

**The first step that differs (E04, E51).** `wilson()` in the statistics file. When all cases succeed the old code gives
0.9999999999999999 as the upper limit, and when none succeed it can give 3.5e-18 as the lower one. MG-1048 set them to exactly 1 and 0
in both languages on 2026-12-10, after the frozen build. Test: the old analysis with today's `stats.py` against C++. E51: 756 of 756
equal, files equal. E51, whole split: 1,022 of 1,022, files equal. E04: 500 of 500, file equal.

**The planted differences were all reported** (values that differ in the result): E04 25, E17 14, E17 seam table 3, E44 17, E50 16,
E51 10. The counts of E04 and E51 include the 2 and 4 Wilson limits above. *My first E17 plant did not show in the result:* it hit main-04, which is outside the scored songs. I moved it to a scored
song and ran it again. The run with the plant in the wrong song is not counted as a check.

**Kappa in E51.** The planted labels reached the three open branches: no pairs (undefined on both sides), expected agreement
of 1 because both always say yes (1.0) and because both always say no (1.0), and one miss (kappa 0.0, interval 0.0 to 1.0,
where resamples without the miss give 1.0). Both sides agree on all.

## 3. Do printed results depend on it?

**No.** The runs of record used the frozen build, which has the old Wilson code, the same as the old Python. In the stored
`result.json` files the old last digit appears in four limits of E04 (by kind of change) and eight of E51 (by kind of cadence). They round to 0 and 1.
No pass or fail uses them at that precision: the bar is 0.90. A re-run with today's build would write 0 and 1 there, so a check
byte by byte against the stored files would report at least these 12 values (the other stored files were not searched).

**What the papers can now say.** Item 26 of `docs/lab/paper/deviations.md` lists these as open: E04 (D2), E17 (D8), E44 (D14), E50 (D17) and E51
(D18). The comparisons they lack are now done, on a later build whose five analysis files have the same code (section 1). One part
of D18 stays: no test names the two passages with a known label fault. In the extra run both were scored, with no
disagreement on either side. The deviation text is approved wording and was not edited.

## 4. Limits

- Both sides read the same replies, so this shows that the analysis is the same, not that the studio is right. Of 60 E50, 60 E04 and
  30 E17 calls made again, all gave the same reply. The revision numbers, new in every reply, were left out; no analysis reads them.
- The new side is build 1996e5c352, not the frozen build itself, which was not run.
- Not run: the E04 negatives from recorded plans (source c) and the refused plantings (none was refused here); the E17
  variant plans; the E44 recorded plans. By the port's own records, planted replies covered the first three old against new, and the E44 plans on
  the C++ side only.
- E44's planted table has 10 columns. The real one is much wider; that is where the run of record hit its time limit.
- The numbers on development songs are not results about the product.
- Compared with the plan: E50 made 1,623 calls, not about 1,500, because the product has more error codes now; the work took about 50 minutes, not 30.

## Second reading by the research lead (2026-12-23, 05:22 EST)

- E44 and E51 were calculated again in another folder, old, new and planted, from the kept replies: the same counts (2,303 of 2,303 and 752 of 756) and the same four Wilson limits. The other three cases were read, not run again.
- The two asks that engineering handed over: the reference material for the constants (MG-1489, AC-2) belongs to RP-362. The method for a melody notation relative to the harmony and for finding phrases (MG-1473, AC-4; OPP-02 and OPP-06) is now RP-783.
