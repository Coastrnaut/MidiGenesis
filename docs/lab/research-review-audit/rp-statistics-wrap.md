# Statistics and evidence reporting: RP-301, 414, 415, 473, 494, 671, 684, 696

Date: 2026-12-22 (EST). Branch base 9e6c798b4d. Product and tool code was read at origin/main b05065ef58. No product
program was built or run and no model was called. "Open" means not confirmed. The ledger is unchanged.

| Item | Result | Where |
|---|---|---|
| RP-301 | Met | `agents-1210b/rp193-supplement-report.md` sections 3, 5 and 6 |
| RP-414 | Met for the paired model studies; one older test is open | section 2 |
| RP-415 | Partly met; needs engineering | section 3 |
| RP-473 | Met by MG-1129 (pass) | section 4 |
| RP-494 | Not met; one defect reproduced, the rest confirmed only by reading the code | section 5 |
| RP-671 | Partly met; the rule is written here, one field is missing in the product | section 6 |
| RP-684 | Met | section 7 |
| RP-696 | Met for the schemas; the commands were not run | section 8 |

## 1. RP-301: a report covers R-1 to R-6 within the spend plan

The report exists. It records 105 of 105 checks passed, 88.765016 USD billed and 88.974656 USD booked, against 358.20 USD
planned. How well the songs followed their briefs is in `rp-paid-items.md` section 2.2. I recomputed the seven rows of its
block table from its table per brief: all equal, and equal to the manuscript. Still open under RP-193: a recount from the
raw score files.

## 2. RP-414: the unit of each paired comparison

The unit is the brief. The same brief was used with several seeds, so its pairs are not independent. An earlier page
(`stats-wrap-2026-12-16.md`) met the two fixture parts: planted identical outputs were flagged in all 60 cells,
and with no true difference the brief-level test reported one 4.75% of the time, against 23.3% for the cell-level test.
It could not redo the studies. The committed cell list now allows it (`rp_statistics_wrap.py`).

All intervals are 90%. "Cell" is Newcombe's method 10. "Brief" is a bootstrap over briefs (10,000 draws, seed 20261222).
The last column counts the briefs in favour of the first arm, in favour of the second, and equal.

| Comparison | Pairs, briefs | Both, first only, second only, neither | Difference | Cell | Brief | Briefs |
|---|---|---|---|---|---|---|
| T1, tools minus direct | 60, 30 | 34, 20, 1, 5 | +0.317 | 0.203 to 0.423 | 0.217 to 0.417 | 16, 0, 14 |
| RR-1, same | 60, 30 | 25, 24, 6, 5 | +0.300 | 0.158 to 0.426 | 0.150 to 0.450 | 19, 5, 6 |
| P3, same | 120, 30 | 52, 48, 8, 12 | +0.333 | 0.239 to 0.419 | 0.242 to 0.425 | 22, 0, 8 |
| T1 and RR-1 | 120, 30 | 59, 44, 7, 10 | +0.308 | 0.218 to 0.392 | 0.208 to 0.408 | 22, 4, 4 |
| RR-1 and P3 | 180, 30 | 77, 72, 14, 17 | +0.322 | 0.244 to 0.395 | 0.228 to 0.417 | 22, 4, 4 |
| T1b medium, limit 12 minus 6 | 60, 30 | 52, 8, 0, 0 | +0.133 | 0.062 to 0.222 | 0.067 to 0.217 | 7, 0, 23 |
| T1b high, same | 30, 30 | 21, 8, 0, 1 | +0.267 | 0.118 to 0.416 | 0.133 to 0.400 | 8, 0, 22 |
| O minus F | 40, 20 | 27, 6, 2, 5 | +0.100 | -0.022 to 0.222 | 0.000 to 0.225 | 4, 1, 15 |
| O minus O-min | 40, 20 | 29, 4, 3, 4 | +0.025 | -0.094 to 0.144 | -0.075 to 0.150 | 2, 2, 16 |
| P2, same | 75, 75 | 38, 6, 11, 20 | -0.067 | -0.157 to 0.025 | -0.160 to 0.027 | 6, 11, 58 |
| O and P2 | 115, 95 | 67, 10, 14, 24 | -0.035 | -0.106 to 0.036 | -0.103 to 0.035 | 8, 13, 74 |

- **No conclusion changes.** The tool and limit differences stay above zero. The four O and P2 intervals still include
  zero; O minus F only touches it (0.000), and its t interval over brief means is -0.019 to 0.219.
- **Pooling hides some dependence.** The brief interval is wider than the cell interval for RR-1 and for both pooled
  tool rows. For T1, P3 and T1b it is about the same or narrower.
- **No identical outputs.** Among pairs where both plans were accepted, none had the same MIDI file: T1 0 of 34, RR-1 0 of
  25, P3 0 of 52, T1b 0 of 52 and 0 of 21, P2 0 of 38. So no arm collapses. For O against F and O-min, hashes were not all
  available: open.
- **Limits.** This is exploratory and was not planned in advance. It covers one model and development briefs, and it says
  which plans or songs completed, not how they sound.
- **E60 has 8 independent workspaces, not 40.** For 8 of 8, the exact 95% lower limit is 0.631; for 40 of 40 it is 0.912.
- **Other comparisons.** RP-031 uses one value per brief. T2 is reported per block. MGChart steps were recounted by song
  in `reframe-mgchart-study2.md` section 34.
- **Open.** `docs/lab/mg621-sentence/results.json` has only averages over 12 runs, so identical arms cannot be ruled out
  per song. E59 is not paired; the manuscript already says that its 72 controls are 24 lengths with 3 seeds each.

## 3. RP-415: what a comparison export must name

Already there: `studio stats proportion` gives the method name, the requested level and all four pair counts;
`studio stats paired` gives the zero rule and the number of zeros. The 27, 0, 0, 27 case is a stored test (method 10:
-0.0351 to 0.0351; method 8: exactly 0 to 0), and Newcombe's published table is matched. Missing: the method version,
the achieved level, and published worked values for the paired, Hodges-Lehmann and single-proportion methods
(`tests/oracles/stats_methods/PROTOCOL.md`, "Published anchors", says "not reached").

**Engineering task (extend MG-1914 and MG-1915, both pending).** Every comparison export names the interval function and its
version, the requested level, the achieved level or "not computed", the zero rule, and the counts both, first only, second
only and neither. Research supplies one published worked value per method group. *Acceptance test:* the exports for
27, 0, 0, 27 and 34, 20, 1, 5 hold every field and match the stored values. Planted exports with a field removed, or with
counts that do not add up to the number of pairs, are refused.

## 4. RP-473: methods 8 and 10

Met by MG-1129. The C++ (`src/analysis/stats/experiment_stats_proportion.cpp:225-262`), the Python
(`scripts/experiments/stats.py`) and the test oracle now each have both methods under their own names, checked against
Newcombe's Table III. Our own recalculation matched that table in 18 of 18 cells for method 8 and 17 of 18 for method 10;
the last differs in the fourth decimal, a slip in
the printed table or in our copy of it. RP-208 stays open for a copy of the article.

## 5. RP-494: the defects of the reproduction tools

| Defect | State at b05065ef58 | Covered by |
|---|---|---|
| M12: the note reader ignores tempo and metre | Reproduced: two small files that differ only in tempo, or only in metre, give equal notes. The separate tempo and metre readers and the event comparison see the change | Use those readers with the notes |
| M2: only the first difference is listed | Present, `tools/evidence/equiv_compare.cpp:89` | MG-1946, pending |
| M8: a file missing on both sides is skipped | Present, `equiv_compare.cpp:317` | MG-2267, pending |
| B1: an excluded name is ignored at every depth | Present, `equiv_compare.cpp:107-111` | None found |
| G1: `--input` is recorded but never given to the two runs | Present, `equiv_run.cpp:199-203` and `269-275` | None found |
| M9: the comparison uses dry runs only | By design, `equiv_run.cpp:200`; the output does not say so | None found |
| B2: `entry analyze` only prints its result | Not checked again | Open |

The comparison defects need the program to run, which this task did not allow.

**Engineering task (new id, or extend MG-2751).** An exclusion names one path, not a name at any depth. An `--input` file
reaches both runs, or the command refuses it. The record says that the runs were dry. *Acceptance test:* (a) two result
files that differ only in `cells[0].host`, with top-level `$.host` excluded, are reported as different; (b) a changed input file
changes the recorded arguments of both runs, or the command exits with a refusal; (c) the record of a dry comparison
says "dry". Each case fails on the present code.

## 6. RP-671: outcomes that look alike

Rule for reports and result files. Give each pair as two separate fields:

1. Written by the model, or filled in by the offline fallback: per section where known, otherwise per role or song.
2. The song was completed, and the song follows the brief.
3. The genre asked for, and the genre used.
4. The round-trip rate, and the number of notes or events lost.
5. The file opened in a music program, and a person heard it.

| Pair | Papers | Product |
|---|---|---|
| 1 | Manuscript limitation on lost role answers (about line 1809) | Per song (`studio_song.cpp:442-444`, `620`) and per role (MG-1141, pass). **No field per section** |
| 2 | E65: 0 silent fallbacks in 1,344 cells, but 87 of 1,368 followed the preset | Separate commands |
| 3 | The parser fell back for 18 of 23 genre names (line 156) | `requested`, `used`, `fallback_announced` (`studio_song.cpp:231-237`) |
| 4 | E07: 68,580 of 68,580 notes | Counts per kind of loss (MG-2120 and MG-2614, pass) |
| 5 | Line 411: the REAPER import is kept apart from the study | Release record keeps import and listening apart; no single result file has both |

**Engineering task (extend MG-2187, pending).** A song record marks each section as model-written, offline or mixed.
*Acceptance test:* a mock model writes two of three sections and the third falls back; the record shows two model-written
and one offline, and a planted record that marks all three as model-written is refused.

## 7. RP-684: the checkers for the paid lines

I ran the checkers of `agents-1210b/b95` (last changed at 7cd5da3e2f) at 9e6c798b4d on a copy, with
`python -I run_tests.py`. All 31 cases gave the expected exit code. Controls pass; the refusals and their reasons:

| Fixture | Reason given |
|---|---|
| T1b: duplicate row | line 31 is a duplicate key, first at line 6 |
| T1b: cut file, no record | 10 cells have neither a row nor a not-run record (with the budget record it passes) |
| T1b: run lock given as "not run" | 10 errors: a run lock is never "not run" |
| T1b: wrong seed | key is not an L2 cell (the same file passes as L3) |
| T1b: bad fields | `tool_calls` missing; `requests` has the wrong type |
| T1b: mock row | real must be true and mock false |
| T1b, RR and O: copied folder | read the final folder only |
| RR: RR-1a given as RR-1b | key is not an RR-1b cell |
| RR: short RR-1b, no record | 1 cell has neither a row nor a record (with the cap record it passes) |
| RR: extra arm in RR-4 | line 301 is not an RR-4 cell |
| RR: seeds swapped in the pair check | seed 32, expected 31 |
| O: run lock given as missing | 4 errors: a run lock is never a missing row |
| O: cap reason on an O row | reason not allowed for O |
| O: same position in a pair | positions must be first and second |
| O: duplicate row | duplicate key; row numbers are not 1 to 80 |

The other two cases are wrong command lines, which exit 2 as expected.

## 8. RP-696: can a misleading output pass the schema?

I planted 25 outputs against `tools/evidence/record-schemas.json` with a small validator (`rp_statistics_schemas.py`).
Each has a control, and all controls pass. **The schemas refuse 6 and accept 19.** They check the shape, not whether the
fields agree. So a valid file is not a correct result: read the fields named here.

| Finding | Planted output accepted | Refused | What to read, or what the code does |
|---|---|---|---|
| Cards | "ok" beside 5 untested; "ok" beside a stale page | - | The command sets "stale" itself (`cards.cpp:815`); read the untested count |
| Clean room | Difference with no offset; "identical" beside a difference | - | Read the list of differences |
| Deviations | No findings with 3 conditions unchecked; no findings beside a count of 2; empty summary | List of unchecked conditions left out | The report prints "Not checked" (`deviations.cpp:483`) |
| Comparison | "identical" beside a file that is only within tolerance; "identical" with no file | Extra field for a synth name | Read the counts and the files |
| Comparison run | Random entry with no seeds, both sides exit 0 | Seeds field left out | Read `seeds` and `seed_list_source` |
| Export | Same name with changed bytes | Hash left out | Compare the hashes; the schema cannot |
| Freeze | A refused check (valid, as intended); "ok" beside a problem | Outcome left out | Read outcome and problems |
| Registry | Changed fixture marked reusable | - | The code refuses reuse when fixture, seeds, build or scripts differ (`registry.cpp:318-357`) |
| Reproduction | "reproduced" with 0 values compared; the same with no counts | - | **The code allows this** (by reading): the outcome depends only on differences found (`reproduce.cpp:392-393`), so if every entry is skipped nothing is compared |
| Reproduction label | Windows run called "independent (verified)" | Free label "independent" | The code refuses that claim (`reproduce_label.cpp:266-267`) |
| Run all | "complete" with every entry reused; the same with no counts | - | Read ran and reused per entry |

**Engineering task (small; no id found).** `mg_evidence reproduce` does not report "reproduced" when no entry, file or value
was compared. *Acceptance test:* when every entry is skipped and no value is compared, the outcome is not "reproduced" and
the exit code is not 0; one entry with equal files still gives "reproduced".

## 9. Wording to correct in the papers

No wrong number was found in the tables checked. In `docs/lab/paper/manuscript.md`:

- **Line 1953**: "repeat the same formula" is in the present tense. It was true of the RC1 code; MG-1129 corrected it on
  2026-12-12. Suggested: "repeated the same formula until MG-1129 (2026-12-12)".
- **Lines 1956-1957** say that a method-10 value appears only beside a method-8 value. Lines 1483 and 1488 give
  three pooled intervals with no method-8 value, and two of them name no method. Method 8 gives 0.219 to 0.391 (T1 and
  RR-1), 0.245 to 0.394 (RR-1 and P3) and -0.104 to 0.035 (O and P2).
- **Line 1485**, "may be too narrow", can now cite section 2: over briefs, 0.208 to 0.408 and 0.228 to 0.417.

## 10. Not checked

Raw score files and request logs, the E59 bundle, the running product and evidence programs, whether the four engineering
tasks have an id under other words, and any article text.
