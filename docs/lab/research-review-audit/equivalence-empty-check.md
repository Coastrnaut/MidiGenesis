# Do the Python-to-C++ equivalence proofs rest on empty comparisons? (R144, 2026-12-23)

Question: engineering found (MG-907; repair MG-4537) that `mg_evidence equiv compare` answers "identical", exit 0, when both
folders lack every file it reads (tools/evidence/equiv_compare.cpp:317 skips a file absent on both sides; :434 starts at
identical). Read only: the report, the 42 entry logs, the test harnesses at c2afc8fc9a (not at each log's commit) and the
MG-963 freeze gate log. Nothing was run. No log names `equiv run`; every entry used `equiv compare` inside its CTest.

## How the entries were classed

- **CONTENT SHOWN**: the log gives a count above 0 of what was compared, or the harness fails when the compared files are missing.
- **COUNT ONLY**: the harness fails unless each side wrote result.json (`result written`, entry_m3.py:125, entry_m7.py:224,
  entry_m8.py:368, equiv_m4.py:677), so at least that file was compared. The log names other files but gives no count, and
  those files and the call log also pass when both sides lack them. The two runs may have ended in the same failure.
- **EMPTY POSSIBLE**: the record shows the dev/synthetic "identical" could carry nothing real: both sides failed alike,
  an empty call log, a branch that passes when both sides raise, or a run that skips with a pass.
- The planted (P) cases of every entry compare named results in process and are not in question here.

| Entry | Class | Evidence | file:line |
|---|---|---|---|
| E01, E03, E07 | CONTENT SHOWN | harness needs each run file to exist and songs/index.csv to be non-empty | tests/r6/runner/entry_m3.py:142-149 |
| E02 | CONTENT SHOWN | 120 ablated outputs, 24 form-score results, 15 ablated plans | equivalence/e02.md:20-21 |
| E04 | CONTENT SHOWN (later) | 12-08: the real D run passes as "skip" without midigenesis_ws; RP-778: 672 cases, 500 values, plant found | tests/r6/e04/test_e04_entry.py:463-466; rp778-equivalence.md:56 |
| E05 | CONTENT SHOWN | 36 item files, 36 lint calls; 18 of 18 classes | equivalence/e05.md:21-22 |
| E06 | EMPTY POSSIBLE | passes if both sides raise; cases.json passes if missing on both | tests/r6/r7/equiv_e06.py:258-260, 280-283 |
| E08 | CONTENT SHOWN | S replay fails on the first argv or clock mismatch; 3 calibration, 6 histories | equivalence/e08.md:22 |
| E09, E10, E11 | EMPTY POSSIBLE | passes if both sides raise; the written-file list may be empty | tests/r6/r7/equiv_m6.py:266-269, 294-298 |
| E13 | CONTENT SHOWN | I: census bytes equal, 2452 records; S compare count only | equivalence/e13.md:27-28 |
| E14, E15, E60 | COUNT ONLY | S/D "identical", call log identical; no count | equivalence/e14.md:21; e15.md:26; e60.md:25 |
| E17 | CONTENT SHOWN (later) | 12-08 S run: both sides stopped on the same non-finite value (not_run); RP-778: 90 records, 19,944 values | equivalence/e17.md:40-43; rp778-equivalence.md:57-58 |
| E26 | EMPTY POSSIBLE | D is a dry run: not_estimable on both, call log empty | equivalence/e26.md:26 |
| E29 | COUNT ONLY | every run file byte for byte, same outcome category | equivalence/e29.md:21, 36 |
| E31 | EMPTY POSSIBLE | S: not_estimable on both; `auto log` and `album links` failed identically | equivalence/e31.md:32-33, 63-64 |
| E32 | EMPTY POSSIBLE | D: not_run route_missing on both (disclosed as D10) | equivalence/e32.md:101 |
| E34, E35, E36, E41, E65 | COUNT ONLY | attempts.jsonl must be non-empty; named run files pass if absent on both | tests/r6/runner/entry_m8.py:376, 393-394 |
| E39 | COUNT ONLY | in-process oracle vs new; written files listed with sha256, no count | equivalence/e39.md:18-20 |
| E42 | CONTENT SHOWN | I: 240 pair rows; no D run in this harness | equivalence/e42.md:22-23 |
| E43 | not_run, holdout_sealed | - | - |
| E44 | CONTENT SHOWN | entry_m3 guard; RP-778: 480 rows, 2,303 values, plant found | entry_m3.py:142-149; rp778-equivalence.md:59 |
| E46 | COUNT ONLY | structure only, every number masked | equivalence/e46.md:19 |
| E47, E48, E49 | COUNT ONLY | D: result written, attempts non-empty, call log | tests/evidence/entries/m4/equiv_m4.py:677-701 |
| E50 | CONTENT SHOWN | by hand: 1,498 calls each side; CTest D run passes as "skip" without midigenesis_ws; RP-778: 88 codes | equivalence/e50.md:68-72; tests/r6/e50/test_e50_entry.py:394-397 |
| E51 | CONTENT SHOWN (later) | 12-08 as E47; RP-778: 756 values, plant found | rp778-equivalence.md:61 |
| E52, E57 | COUNT ONLY | named file byte-identical, same outcome category | equivalence/e52.md:23, 37; e57.md:22, 35 |
| E56, E58 | CAN'T TELL | D runs only when midigenesis_ws is present; the I comparison was deferred (D20, D22) | equivalence/e56.md:21-22; e58.md:21-22 |
| E59 | CONTENT SHOWN | 18 control SMFs; I: 216 controls | equivalence/e59.md:18-19 |
| E63 | not_run, holdout_sealed | - | - |
| E64 | CONTENT SHOWN | entry_m3 guard; 9 perturbed SMFs per song through songs/index.csv | equivalence/e64.md:18 |

Tally of the 42 entries: CONTENT SHOWN 15 (E04, E17 and E51 only through RP-778, on a later build), COUNT ONLY 16,
EMPTY POSSIBLE 7 (E32 already disclosed as D10), CAN'T TELL 2, holdout-sealed 2. No log shows a comparison of zero
files: every runner-based comparison required a result.json on both sides. The real gap is "both sides failed
alike". E31's S run is the clearest case: it was recorded as identical while the studio refused the call on both sides.
That fault later reached the runs (manuscript item 25). The gate log (MG-963/20261209T200610Z) shows only "Passed" and
times, not the "skip" lines, so whether the E04, E50, E56 and E58 real runs ran there stays open.

## Saved outputs (step 2)

Every comparison wrote its output (`comparison.json`, `real-comparison.json`) into a temporary test folder. A name search
of MidiGenesis-tmp (about 5 minutes, may be incomplete) found none of them kept. The only kept pairs are MG-907's own fixtures: tests/evidence/equiv/real/e35 (8 files
a side, both not_estimable) and tests/evidence/equiv/pairs/base (5 files). Listing: C:/GIT/MidiGenesis-tmp/research-r/R144/.

## Paper sentences that rely on it (not edited)

- manuscript.md:594-595 ("Item 26: the move of the analyses from Python to C++ was compared old against new ...").
- manuscript.md:1364 (deviation table row 26, same claim, lists the 13 open entries).
- manuscript.md:2030-2031 (item 25: E31's fault was "on record ... in an equivalence note").
- experiments.md:1290-1416 (Track C1 record check: "every equivalence test passed"; 1399 repeats "no log reports a
  field that differs"; 1413 "r7_equiv_* verdicts Pass"). C1 checked hashes and pass lines, not what each test compared.
- deviations.md:209 (item 26, approved wording: "no log reports a field that differs"). technical-report.md and
  mgchart-manuscript.md have no such sentence. rev13-reproduction-plan.md:289 (C1 step) relies on the passing tests.
Suggested reading for the paper's writer: item 26 stays true as worded, but "compared" means mostly dev and dry runs.
Several of those ended in the same failure on both sides (E17, E31, E32, E26).

## What a re-run needs (only after MG-4537 is built)

1. `equiv compare` refuses an empty or unrelated pair and reports the number of files and fields compared.
2. Each harness records that count and fails below 1. It also fails "both sides raise" and "same not_run" unless that
   case is a declared planted one (equiv_m6.py:266, equiv_e06.py:258), and a missing midigenesis_ws counts as Not Run.
3. The comparison JSON of each entry is kept beside the gate log, so the counts can be read later.
4. Re-run first the six EMPTY POSSIBLE entries and E56/E58 on development inputs, with a run that reaches a real outcome
   (for E31, a build where `auto log` answers). Labelled post hoc, as rev13 C2. It cannot change any entry of record.
