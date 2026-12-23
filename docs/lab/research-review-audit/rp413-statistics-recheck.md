# Are the statistics in the papers right? (RP-413, RP-669, RP-709)

Date: 2026-12-22 20:03 EST. Branch research-runs37, from research/paper 4df3238a41. Document work only: no product program, no
model, no network. Papers read: `docs/lab/paper/manuscript.md` and `technical-report.md` at that commit. They were not edited.

## 1. Plan, written before any recomputation

**Question.** Does each interval, p value, rate and median in the two papers follow from the record it names? Is the
unit counted right? Is a result that shows nothing worded as "not shown"? Do values near a limit say so?

**Records.** X1-X7: `x12_results.json`, `x3_results.json`, `x567_results.json`, `x1_pairs.jsonl`, `x2_runs.jsonl` and the X4
case file, in the research worktree's `out/paper-exp/run1`, each checked against the sha256 in `artifact-manifest.json`.
X8: `paper/exp/x8-results.json`. RC1: `MidiGenesis-out/rc1/offline/<entry>`, each result file checked against the
hash printed in Table T16. Paid lines and later studies: the committed tables per brief or cell. Raw request logs and
closed folders stay closed.

**Method.** One new script that uses only the standard library and imports nothing from the project. Exact tests count whole
numbers. Bootstraps use 10,000 draws and a fixed seed.

**Rule for "differs".** A count, a median or an exact p must be equal when rounded as printed. A bootstrap limit may differ by
0.01, or by one step of the data where the statistic can take few values; a larger gap counts as a difference. A number printed in several
places is counted once and all its lines are named.

**Older work.** `stats-check.md` (12 December) and `rp-statistics-wrap.md` (22 December) recomputed part of this. Their numbers are
recomputed again here where the record is open; where not, the page says that the older check is the only one.

**RP-669.** 19 of the 24 pieces share one preset. Planned: the same intervals and tests with presets as groups, and with the
19 pieces left out or counted as one. With 6 presets or fewer, an interval over presets is weak; the page will say so.

**RP-709.** List every printed value that is equal to a limit, or within 10% of it, and check whether the text says so.

**Planted failures.** The script must report a difference when a stored value is changed by one unit in the last printed digit.

