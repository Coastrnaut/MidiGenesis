# RP-210 deviation 001: red-team fixes to the T1 and T2 analysis plan, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note (the plan's "dated amendment"), written before any released T1 or
T2 file was opened by research and before any figure of `lanes/t1-t2-reports.md` was filled. Doc-only research record.

- Applies to: `lanes/t1-t2-analysis-plan.md` at commit c37055734, blob sha256
  75715233d34f50b01175c146778bb9ca49fec62400c40a8fb755ca43e96eed37 (unchanged at the time of writing).
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §2 (210-1..210-8).
- Precedence: the plan's "Amendments: None" is read as pointing to this note. Where this note and the plan differ,
  this note governs; RT-3 checks every rule against the plan plus this note. The plan is not edited. A later change is
  deviation 002 under the 210-1 rule below.
- Exposure statement (required by 210-1 below): the author of this note did not open `t1-report.md`,
  rulings-2026-12-10.md, any cells file, result.json, MidiGenesis-out, any lane log, any run folder or output, or any
  T1 or T2 value, and opened, listed or searched no held-out path. Nothing was built or sent. 0 USD. The only thing run
  was the §1 210-6 synthetic block below, with `python -I` in a scratch folder, on planted numbers.

## 1. Fixes

### 210-1 (major): no rule replacement after T1 outcomes could be known

Replaces the last sentence of plan §2 ("confirm or replace"). For every rule whose source reads "ruling ____" or "b4
default, no ruling" (T1-R5, T1-R9, T1-R11, T1-R12, T2-R4, T2-R5, T2-R6, T2-R8, T2-R9, T2-R13, T2-R14 and the §5 rows
that cite b4 G2, G3, G4 or G5), the research lead may do only one of two things:

1. **Confirm**: fill the ruling reference; the rule text (as amended by this note) stays word for word.
2. **Withdraw**: the rule then reads "not applied". The report names the topic, says no rule was applied, and lists
   every cell, pair or block the rule would have touched.

No rule text may be replaced. Any change to a rule's text after this note is a dated deviation (002 onward) whose
first line states whether its author had read `t1-report.md`, the rulings file, or any T1 or T2 value. If the answer is
yes, or is not stated, the amended rule is reported beside the original rule, both computed, and the original rule
alone decides the verdict sentence. T1 has run, so this applies from now to both studies.

The text changes made in this note (210-2, 210-3, 210-4, 210-5, 210-8) are made by an author who read none of those
files (exposure statement above), so they replace the plan's text rather than sit beside it.

### 210-2 (major): T1-R9 when an arm has 0 accepted cells

Added to T1-R9 (rule (c)):

- direct arm 0 accepted and tools arm more than 0 accepted: (c) holds;
- tools arm 0 accepted (whatever the direct arm): (c) fails;
- both arms 0 accepted: (c) is "undefined", and the T1-R10 verdict sentence is "no benefit per USD shown at limit 6"
  (the same sentence as a failed (b) or (c) when (a) holds; if (a) fails, "limit 6 still binding" stands).

### 210-3 (minor): h and a defined

Added to T2-R3: h = the number of role loops in the song that end in `tool.loop_limit`; a = the number of approved
proposals in the song. Both are counts per song (row); both stay defined when f is undefined (T2-R4).

### 210-4 (minor): units of the T2-R9 means

T2-R9 reads:

- "Mean f at 1500 (both turns)" = the mean, over the complete blocks in which all four f values are defined (the same
  block set `tokens_effect` uses), of the block's mean of f(1500, 4) and f(1500, 8). A block with any undefined f adds
  nothing to this mean and is listed (T2-R4).
- "Mean USD per song at 1500" and "at 400" = the mean billed USD over all songs (rows) of all complete blocks at that
  token level, both turn levels together, whether or not f is defined.

### 210-5 (minor): T2 verdict sentences

Added as T2-R17. Each sentence is preceded by the T2 label "unfrozen build 8555d5e46, MIDI lane exploratory study T2;
not evidence". "Tokens holds" means every part of T2-R9 holds; "turns holds" means T2-R10 holds.

| Tokens (T2-R9) | Turns (T2-R10) | Verdict sentence |
|---|---|---|
| holds | holds | "the 1500 role token cap and 8 role turns both helped on this task" |
| holds | does not hold | "the 1500 role token cap helped on this task; 8 role turns showed no clear benefit" |
| does not hold | holds | "8 role turns helped on this task; the 1500 role token cap showed no clear benefit" |
| does not hold | does not hold | "no benefit shown for the 1500 role token cap or for 8 role turns on this task" |

If the tokens estimand is undefined (no complete block with all four f defined), "tokens" reads "undefined" and the
sentence uses the "does not hold" wording with "(tokens effect undefined)" added.

### 210-6 (minor): a null planted table

Added to plan §6.3. sha256 of the block below saved as a file with LF line ends and a final newline:
`b0ad34044317964b75cc705f6702bb49d3f4f970e2679b3ebcab3b0f492c59e1`. It imports `t2_boot.py` (sha256
930d8ca5427243c16867d2319c688f34c17b99cffeb86c6de34f8304bb864473, re-checked before the run) from the same folder.

```python
# RP-210 deviation 001, 210-6: null planted table (no run data). Imports t2_boot.py (sha256 930d8ca5...4473).
import sys; sys.path.insert(0, ".")
import random
from t2_boot import CELLS, tokens_effect, turns_loop_limit, turns_approvals, bootstrap, excludes_zero_favourable
rng = random.Random(2)
blocks = []
for i in range(24):
    f, h, a = {}, {}, {}
    for c in CELLS:
        f[c] = min(1.0, max(0.0, 0.25 + rng.uniform(-0.05, 0.05)))
        h[c] = 2 + rng.choice([0, 0, 1]) - rng.choice([0, 0, 1])
        a[c] = 3 + rng.choice([0, 1]) - rng.choice([0, 1])
    blocks.append({"f": f, "h": h, "a": a})
blocks[5]["f"][(1500, 8)] = None
print("point", round(tokens_effect(blocks), 6), round(turns_loop_limit(blocks), 6), round(turns_approvals(blocks), 6))
for k, (lo, hi, m) in bootstrap(blocks).items():
    print(k, round(lo, 6), round(hi, 6), m, "includes 0:", lo <= 0 <= hi, "excludes favourable:", excludes_zero_favourable(lo, hi))
```

Result, 2026-12-10, Python 3.12.10, `python -I` (planted table: true tokens, loop_limit and approvals effects all 0;
24 blocks, one with an undefined f): points 0.008977, 0.020833, 0.1875; 90% intervals tokens (-0.001395, 0.018708),
loop_limit (-0.1875, 0.229167), approvals (-0.0625, 0.458333), 10,000 replicates each. Each interval includes 0 and
none excludes 0 in the favourable direction, so the code does not report an effect that was not planted.

### 210-7 (minor): full b4 sha256

The b4 source row of plan §1 reads: `agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md` at fc202eee4, sha256
`885d4f08d8649b606be82ac582003d8bdd41ed60f39d5b866dc8c57f849b4305` (recomputed 2026-12-10 from the committed file
at fc202eee4; the file is unchanged since).

### 210-8 (minor): the first attempt with model output is the record

Replaces T1-R12's "its last attempt that reached the model" and the §5 first row's "the last attempt that reached the
model is the cell" with: "the first attempt that produced model output is the cell's record; any later attempt is
listed with its folder and never used". The same applies to T2-R14: if the release record names a later attempt for a
row and an earlier attempt of that row also produced model output, the earlier one is used and the later one is
listed. 0-token billing refusals produce no model output and stay operational, counted and listed.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 210-1 | major | fixed | §1, 210-1: confirm or withdraw only; text changes are dated deviations with an exposure statement, reported beside the original if exposed |
| 210-2 | major | fixed | §1, 210-2: the 0-accepted-cells rule for T1-R9 |
| 210-3 | minor | fixed | §1, 210-3 |
| 210-4 | minor | fixed | §1, 210-4 |
| 210-5 | minor | fixed | §1, 210-5: four T2 verdict sentences |
| 210-6 | minor | fixed | §1, 210-6: null planted table run, each interval includes 0 |
| 210-7 | minor | fixed | §1, 210-7: full sha256 |
| 210-8 | minor | fixed | §1, 210-8 |

Counts: 8 findings (2 major, 6 minor); 8 fixed; 0 deferred; 0 rejected.
