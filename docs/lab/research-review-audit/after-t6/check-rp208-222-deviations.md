# Non-writer check of the RP-208/210/211/212 and RP-218..222 deviation notes 001

Date: 2026-12-10 (EST). Reviewer: a doc-only non-writer agent. It wrote none of the checked notes, none of the records
they amend and not the red-team review `after-t6/review-rp208-222.md`.

Outcome-blind statement: written without opening rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log,
t1-report.md, any run folder or run output, and without opening, listing or searching any held-out path. Nothing was
built, run as a binary, sent or bought; no token taken. 0 USD. The only code run was the Python blocks printed in the
checked records, copied to a scratch folder and run with `python -I` (Python 3.12.10), plus `git show <commit>:<path> |
sha256sum` on committed blobs. Source files read for judgement only: `src/analysis/critique_faults.cpp` and
`src/analysis/analysis.cpp` (metric definitions), at HEAD of research/paper (848405f37).

Subject (HEAD 848405f37): `rp208-method10-table3-check-deviation-001.md`, `lanes/t1-t2-analysis-plan-deviation-001.md`,
`rp211-metric-falsification-residue-deviation-001.md`, `rp212-qwen-critique-calibration-deviation-001.md`,
`after-t6/rp-218..222-*-deviation-001.md`.

## Verdict: FAIL (one required item missing; everything else passes)

The one failing item: RP-220 has no rule for a seam that declares no key relation (§1.2 below). It needs a
one-paragraph deviation 002, committed before any A4 fixture runs. With that added, the set passes. The other items
listed in §4 are minor and should go into the same deviation 002 commits. None of them is a blocker.

## 1. Check 1: one disposition per finding, and does the fix answer it

All 54 findings of the review (21 major, 33 minor; X-1 counted once) have exactly one disposition row: 208 3/3, 210
8/8, 211 5/5, 212 7/7, 218 7/7, 219 6/6, 220 6/6, 221 6/6, 222 5/5, and X-1 appears in each of the five after-T6 notes,
with the RP-219 variant that 219-1 requires. No finding is rejected. The six "waiting step" items named in the commit
message are 208-2 (T012), 212-7 (re-check at T6, before T009), 218-3 (MG-1157/1158), 219-1 (deviation 002 before the
first call), 221-2 (raw event fixture path) and 222-1 (MG-1162). Each one has a named owner and a gate before the
first case. Each fix answers its finding as the review asked, with the exceptions below.

### 1.1 RP-222: `failed` label: present

222-1 adds `failed` as a fourth label. It applies when a leg ran unpatched with all its inputs and an entry failed or
was not reproduced. It reserves `label conflict` for a true mismatch and blocks every receipt until MG-1162 emits all
four labels. Answers the finding.

### 1.2 RP-220 A4: planted key-relation fail case present; the "undeclared" rule missing

- Present: the closed list of five relations, fixture FX-A4-F2 (a seam declared `dominant`, realised +6 semitones, a
  tritone that is in no listed relation, so it is a clean fail case), and the rule that A4 is valid only if FX-A4-P
  holds and both FX-A4-F and FX-A4-F2 give `violated`. This answers 220-2.
- Missing: there is no rule for a seam that declares a tempo band but no key relation. The note instead says "a
  declared relation outside this list is `not_applicable (not declared)`". That sentence is about a different case,
  and its label is wrong: that relation was declared. **Required fix (deviation 002, before any A4 fixture runs):**
  "A seam with no declared key relation has its key part recorded `undeclared`. That is neither `holds` nor
  `violated`, and it is not counted in the k of n. The seam is read on its tempo part alone, labelled so. A declared
  relation outside the closed list is `not_run (relation not in list)`, not `not_applicable (not declared)`."
- Minor inconsistency (same deviation 002): if A3 is `not_run` or `invalid`, A4 may be read "on its tempo part only".
  But A4 is valid only if FX-A4-F2 gives `violated`, and that cannot happen without A3's field. State that in this
  case A4's validity rests on FX-A4-P and FX-A4-F alone, and that its key part is `not_run (A3 not valid)`. Also, in
  the table, 220-2 reads "fixed" and the counts say "0 deferred", but FX-A4-F2 waits on MG-1161. Mark it "fixed (fixture
  deferred to MG-1161, owner engineering lead)".

### 1.3 Other answers checked and accepted

208-3 (cap 0.00005, judged at z 1.959964; a difference from another z is a FAIL with its cause), 210-1 (only confirm
or withdraw; a change by an exposed author is reported beside the original and never decides), 210-2 (all three
zero-accepted cases), 211-1 (fixtures and hand counts are committed before any studio call; first result kept), 211-2
(agreement column, never re-explained), 212-1, 212-2, 218-1 (controls M1-M5; M2: 4x60/140 - 4x60/141 = 12.2 ms per bar,
as stated), 218-4, 219-2, 220-1, 220-3, 221-1, 221-2, 222-2: each answers its finding.

## 2. Check 2: recomputed numbers and hashes

| Item | Stated | Recomputed | Result |
|---|---|---|---|
| RP-212 `rp212_stats.py` (record §4.3, extracted) | b52825ab…1092 | b52825abdd871928a936cc3a5f239a5d485855205d798bd2a26f8b7d01261092 | match |
| RP-212 S4 block sha256 | 82e1ddde…df8a | 82e1ddde3021465d9e8ddb5a9f7bd17ac9cde17b3cf95b2ecb21f0d6ef99df8a | match |
| RP-212 S4 kappa, interval | 0.571429; (0.334842, 0.80597), 0 undefined | 144 units, 0.571429; (0.334842, 0.80597), 0 undefined | match; plan totals 72/96 and 6/48 checked by hand |
| RP-210 `t2_boot.py` (plan §6.1, extracted) | 930d8ca5…4473 | 930d8ca5427243c16867d2319c688f34c17b99cffeb86c6de34f8304bb864473 | match |
| RP-210 null block sha256 | b0ad3404…59e1 | b0ad34044317964b75cc705f6702bb49d3f4f970e2679b3ebcab3b0f492c59e1 | match |
| RP-210 null table | points 0.008977, 0.020833, 0.1875; intervals (-0.001395, 0.018708), (-0.1875, 0.229167), (-0.0625, 0.458333) | identical; 10,000 replicates each; each includes 0, none excludes it favourably | match |
| RP-211 C07 B | 0.991313 | (11 x 2/24 x log2 12 + 2 x 1/24 x log2 24) / log2 13 = 0.991313; the 24 listed steps from 66 give 25 notes, range 65-77, last 65 | match; card and code (`analysis.cpp:340-344`) both use min(12, abs) over 13 bins, zeros included |
| RP-211 C01 | A 8/16, B 16/16 | every B note is 1 semitone from a chord tone with no tie; ticks are bar starts and +960 | match |
| REV-13 pin | e1a3f60dc…, e2d8eb6c…c9c4 | blob e2d8eb6c5cd40254cb8e4c1aec76f3bd0d303277870da1e448b3e8bcecccd9c4; e1a3f60dc is the last commit touching the file at HEAD | match |
| reproduction-rules.md pin | 01c45bfe0…, 5291a33c…9a6a | blob 5291a33caf105082dac02b1cc24dc08fd134a3f3464ad32731d7a0bddb6e9a6a; still the last commit touching the file at HEAD | match |
| b4 source | fc202eee4, 885d4f08…4305 | 885d4f08d8649b606be82ac582003d8bdd41ed60f39d5b866dc8c57f849b4305; fc202eee4 is the last commit touching the file | match |
| Review blob at 06d7ba7b4 | 62b56bb5…cd76 | match | match |
| Amended records (c37055734 = HEAD) | 7f8916eb…, 75715233…, 1f355e5d…, 631af690… | all four identical at c37055734 and HEAD | match, unchanged |
| RP-218..222 protocols (e5f633a17 = HEAD; RP-218 also b1e5f72cf) | e6366634…, e8061cd3…, 83d9a239…, f38b0293…, b5c46ad9… | all identical | match, unchanged |
| `critique_faults.cpp` | 5b6f57a7…, sizes {2, 8}, class order | blob matches at 86727d490 and HEAD; sizes {2, 8}; the six classes in the stated order | match |
| cddd8b152 | manifest of 46 files | commit adds `bin-root-release-manifest.txt`, message "46 files" | match (that the binaries were built from 3190b5597 is taken from the protocol, not re-verified) |

No arithmetic or hash error found.

## 3. Check 3: the writer's own choices, judged on merits

| Choice | Decision | Reason |
|---|---|---|
| First 48 per table in manifest order (218-4, 221-3) | keep | The selection is mechanical and fixed before data. The manifest order is the lane's pre-fixed run order, not an outcome. One addition (minor): the manifest must be the lane driver's own closing manifest, unedited, with its blob sha256 checked against the driver's write. A hand-edited or re-sorted manifest is refused. |
| RP-212 sizes 2 and 8 bars; seed 1000b + 10c + s | keep | The sizes are read from code (`critiqueFaultSizes()` = {2, 8}). The seed formula gives 96 distinct values (1011..8062) with no collisions, and there is a re-check at T6. |
| RP-219 12 fallback briefs N1-N12 | keep, with one addition | The briefs are varied (12 keys, 3 meters, 12-32 bars), written blind, and used only in order. Addition (minor, in deviation 002): the DEV list file must be at a commit no later than e5f633a17, or its blob must be unchanged since then. Otherwise the lead could reorder or rebuild the list after RC1/T1, and "the first 12 in file order" would be a choice in disguise. Report how many slots are fallbacks. |
| RP-220 A3 released key estimate, no key-signature fallback | keep | A fallback would let the field be picked after seeing which one passes the fixture, which is the 220-1 concern. `not_run` is the honest outcome. Note for the report: key estimators confuse relative and parallel keys, so an "exact" A3 rule on real albums may show violations caused by the estimator. Describe these; do not explain them away. |
| RP-222 bounds 24 h / 72 h / 2 h stall | keep the bounds, change the stall rule (minor) | 24 h and 72 h are generous for a build plus tests and for re-running the offline entries. A 2 h log silence alone can stop a healthy leg whose single step runs long without logging. Stalled should mean no new log line for 2 h AND no live process of the leg, the same test as the project's own heartbeat rule. |
| RP-211 C01 16 half notes | keep, with one addition | This is better than the record's version. `analysis.cpp:250-258` counts every note with start % beat == 0. With the record's 32 quarters, all 32 would count, not 16. With half notes on beats 1 and 3, the count is exactly 16 whether "on-beat" means every beat or beats 1 and 3. Addition (minor, before the 211-1 fixture commit): the metric counts on-beat notes of every pitched track (`analysis.cpp:236`), so C01 must contain the melody as its only pitched track. A realised chord or bass track would change the denominator and make the hand count wrong. |

## 4. Check 4: rules still open without a before-first-case deadline

| # | Sev | Open rule | Required fix and deadline |
|---|---|---|---|
| K-1 | **required** | RP-220 A4: no "undeclared" rule (§1.2) | deviation 002 before any A4 fixture runs |
| K-2 | minor | RP-220: A4 validity when A3 is not valid; 220-2 disposition wording (§1.2) | same deviation 002 |
| K-3 | minor | RP-218 218-2 cause 4: the "independent read" may be either the released MIDI read command or the MG-1156 event dump, chosen later. Also, cause 2 (within 1 tick) comes before cause 4, so a real 1-tick export defect is filed as host rounding. | Before the first row: name one read (the MG-1156 event dump first; the released read command only if there is no dump), and apply cause 2 only when the independent read of the export matches the source events. |
| K-4 | minor | RP-219 DEV list commit not bounded (§3) | in deviation 002, before the first call |
| K-5 | minor | RP-211 C01 single pitched track (§3) | in the 211-1 fixture commit, before any studio call |
| K-6 | minor | RP-222 stall rule (§3) | deviation 002, before the first leg |
| K-7 | minor | RP-218/221 manifest must be the driver's own (§3) | deviation 002, before the first row |

Every other deferred step already has a gate before the first case (§1). No rule found is left with no deadline
besides K-1..K-7.
