# T1 and T2 analysis plan (RP-210): pre-registered before T6

Status: **pre-registered, before T6**. Doc-only research record, 2026-12-10 (EST). Spec: `specs/rp-210-t1-t2-reports/`.
This file is fixed at the commit that adds it; its sha256 goes into the header of `lanes/t1-t2-reports.md` before any
released file is opened. Any later change is a dated amendment at the end, made before T6, never after a released
file has been read.

Outcome-blind: no run folder, cells file, result.json, lane-log result field, T1 result value (the working note
`t1-report.md` was not opened) or rulings-2026-12-10.md was read; the holdout was pruned from every search. Nothing was
built, run or sent. Every number below is from a protocol, a design note or a synthetic check.

Both studies are MIDI-lane exploratory studies, **not evidence**, never pooled with RC1, with each other or with any
other lane (protocol §1).

## 1. Sources

| Source | Identity | Used for |
|---|---|---|
| `midi-lane-studies-protocol.md` §1-§3, A1-A8 | sha256 9c4900dd6ee236739f3c92391cf28d96c96c69369e1b3051eb0f4ac7170cb24f (ec5c4bf0a; cited by deviation item 43) | frozen design |
| `agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md` Part 0 (G1-G5, T2-1..T2-7) and Part 2 | fc202eee4, sha256 885d4f08…4305 | pre-outcome rule proposals |
| `t2-order.txt` | sha256 7438a6cc8cdb2e293355d937fff78be914dda3b68165ba90aa46314733d46fe7 (A3) | T2 rows, blocks, cells |
| `rp208-method10-table3-check.md` §2-§3 | RP-208 record | Newcombe definitions and function |
| T6 release record | ____ (path, commit) | released files (after T6) |
| T2 field map at 8555d5e46 | ____ (lead, file:line) | T2 field names (after T6, before any result.json) |

## 2. Source rule

Every rule below names one source: a protocol section or amendment; a research ruling reference, written as
"ruling ____" for the research lead to fill from the rulings file (this agent did not read it); or "b4 default, no
ruling" where b4 proposed a rule and no ruling reference is given. Rules of the last kind are listed in the handoff for
the research lead to confirm or replace before T6.

## 3. T1 rules (bench tool budget, frozen binary 3190b5597, engineering share)

Label: "MIDI lane exploratory study T1, engineering share; not evidence".

| # | Topic | Rule | Source |
|---|---|---|---|
| T1-R1 | Line | Two seed halves, `--seeds 2` then `--seeds 3`, all other flags frozen | A2 |
| T1-R2 | Unit and pairing | Pair = (prompt, seed) with both arms present; up to 60 pairs | §2 |
| T1-R3 | Outcome | Accepted cell = `status == "ok"`; the `accepted` integer is not used; repair turns = `repairs`; loop_limit = tools-arm `error` code | A1 |
| T1-R4 | Estimand | Paired difference in acceptance, tools minus direct, over complete pairs | §2 |
| T1-R5 | Interval | 90% two-sided, Newcombe 1998 method 10 (numerator max(eh - fg - n/2, 0) if eh > fg), z = 1.644854; method 8 (plain phi) shown as a named sensitivity row | §2; b4 G1; ruling ____; RP-208 |
| T1-R6 | Cells | e = both ok, f = tools ok only, g = direct ok only, h = neither | RP-208 §2 |
| T1-R7 | Rule (a) | At most 3 of 60 tools cells end in `tool.loop_limit`; scaled to 5% of tools cells run, rounded down, if fewer run (1 of 30 if only the seed-2 half ran) | §2, A2; b4 T1b-1 analogue |
| T1-R8 | Rule (b) | Point estimate >= 0 and 90% lower bound > -0.10 (judged on method 10) | §2 |
| T1-R9 | Rule (c) | Tools USD per accepted cell <= 2 x direct USD per accepted cell; billed USD from the wire log | §2; b4 G5; ruling ____ |
| T1-R10 | Verdict sentence | All three hold: "the validator tool loop pays at limit 6 on this task"; (a) fails: "limit 6 still binding"; (a) holds and (b) or (c) fails: "no benefit per USD shown at limit 6" | §2 |
| T1-R11 | Exclusions | Pairs with a provider-refused cell (no model output, not successfully rerun) excluded and listed; sensitivity counts the refused cell as not accepted | §2; b4 G3; ruling ____ |
| T1-R12 | Attempts | A cell's record is its last attempt that reached the model; 0-token billing refusals are operational, counted and listed | b4 G2; ruling ____ |
| T1-R13 | Cut line | If cut, complete pairs are analysed and the cut is reported | §2 |
| T1-R14 | Secondaries | loop_limit cells (tools arm); provider calls and repair turns per cell; USD per accepted cell per arm; offline diagnostics of kept plans as guards only | §2 |
| T1-R15 | Note | The working note `t1-report.md` is read only after T6; every difference between it and this report is listed | spec FR-006 |

## 4. T2 rules (role tokens x role turns, unfrozen build 8555d5e46, reserve share)

Label: "unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence".

| # | Topic | Rule | Source |
|---|---|---|---|
| T2-R1 | Build and session | 8555d5e46, `--session-output-tokens 32768` in every cell; (400, 4) is the study baseline, not the product default | A4-b, A5, A7 |
| T2-R2 | Design | 2 x 2 cells {400, 1500} x {4, 8}; 12 briefs x seeds 1, 2 = 24 blocks, 96 rows in t2-order.txt order, one stream | §3, A3, A6 |
| T2-R3 | Outcome | f = failed role loops / role loops per song; failed = ends in `response.tool_input`, `response.truncated` or `tool.loop_limit`, or refused unsent for `budget.tokens`, or granted cap below the cell's role cap because the session total ran low | §3, A4 |
| T2-R4 | Undefined f | 0 role loops: f undefined; the block leaves the tokens estimand only and is listed; h and approvals stay defined | b4 T2-1; ruling ____ |
| T2-R5 | Complete block | All 4 rows have an analysable final attempt (any rc, including plan refusal and route failure after tokens); a row with no analysable attempt makes the block incomplete; incomplete blocks listed and excluded | §3, A6; b4 T2-2; ruling ____ |
| T2-R6 | Failure after tokens | Not resent; loops as recorded; a loop cut by the failure counts as failed only if it ends in a T2-R3 code, otherwise left out of numerator and denominator and listed | b4 T2-3; ruling ____ |
| T2-R7 | Estimands | tokens = mean over blocks of [mean(f(400,4), f(400,8)) - mean(f(1500,4), f(1500,8))]; loop_limit turns = mean over blocks of [mean(h(.,4)) - mean(h(.,8))]; approvals turns = same, 8 minus 4 | §3 |
| T2-R8 | Bootstrap | 90% percentile over complete blocks, 10,000 resamples, `random.Random(20261209)`, `choices(blocks, k=n)`, the three estimands on the same resamples in the order tokens, loop_limit, approvals; nearest-rank 5th and 95th percentiles; "excludes 0" = both bounds strictly favourable; [0, 0] does not exclude 0 | §3; b4 T2-6; ruling ____ |
| T2-R9 | Tokens positive | Mean f at 1500 (both turns) <= 0.30; tokens lower bound > 0; completed songs at 1500 >= at 400 minus floor(2n/24) over n complete blocks (all-song counts beside); mean USD per song at 1500 <= 2 x at 400 | §3; b4 T2-5; ruling ____ |
| T2-R10 | Turns positive | Both turns intervals exclude 0 in the favourable direction (fewer loop_limit hits and more approvals at 8) | §3 |
| T2-R11 | A4 counts | `budget.tokens` refusals and reduced caps per song, reported per cell; at 32768 they should be 0 in the 400 cells, otherwise counts stated | A4, A4-b |
| T2-R12 | Secondaries | Approved proposals per song, song completion, plan validity, offline diagnostics as guards, billed USD and wall time per song | §3 |
| T2-R13 | Field map | Field names at 8555d5e46 from the lead (file:line), accepted in a dated line here before any result.json is opened | b4 T2-4; ruling ____ |
| T2-R14 | Attempt folders | Read the folder the release record names for each row (attempt suffix as the lead states); earlier 0-token attempts are operational | b4 T2-7, G2; ruling ____ |
| T2-R15 | Stops | Songs stopped by the cap, a key refusal, the reserve 100.00 USD limit or the Sat 22:30 EST time stop are logged, not rerun; their blocks are incomplete | §3, A6, A8 |
| T2-R16 | Listening | None by research; the owner's optional blind pairs are outside this report | §3 |

## 5. Operational events (both studies)

| Event | Class | Source |
|---|---|---|
| 0-token billing refusal (credit or spend 400), rerun as attempt 2 | operational; the last attempt that reached the model is the cell | b4 G2; ruling ____ |
| All keys refused, no attempt reached the model | missing (T1: pair excluded, sensitivity failed; T2: block incomplete) | b4 G2, G4 |
| Provider refused before answering, not rerun | T1: excluded pair; T2: row missing | §2; b4 G3 |
| Content refusal, `response.tool_input`, `response.truncated`, `tool.loop_limit`, invalid plan | outcome (not accepted / failed loop) | §2, §3; b4 G3 |
| Budget or cap code ends a cell mid-cell | missing (pair or block excluded, listed); T2's own `budget.tokens` role refusals are outcomes (T2-R3) | b4 G4; A4 |
| Cell never started (cap or time stop) | missing | §2, §3 |
| USD | billed from the wire log; a 0-token refusal billed 0 with its booked worst case shown beside it, labelled | b4 G5; ruling ____ |

## 6. Analysis code (standard library only; no repository import)

Run each block as its own file with `python -I` (the T1 check imports the RP-208 function from the same folder).
sha256 of each block saved as a file with a final newline: RP-208 function `a128a30c…1cc6` (RP-208 record §3.1),
`t2_boot.py` `930d8ca5427243c16867d2319c688f34c17b99cffeb86c6de34f8304bb864473`, `t1_check.py`
`4c0cbac9368397099929142a56753762a93bc32c2275e274bef542d1f8dd98e1`.

### 6.1 t2_boot.py

```python
# RP-210 T2 analysis code (pre-registered before T6; b4 T2-1, T2-5, T2-6). Standard library only.
# A block is a dict: {"f": {(t, k): rate or None}, "h": {(t, k): int}, "a": {(t, k): int}}
# with t in (400, 1500) and k in (4, 8); f is None when the song had 0 role loops (T2-1).
import math, random

CELLS = [(400, 4), (400, 8), (1500, 4), (1500, 8)]

def tokens_effect(blocks):
    ok = [b for b in blocks if all(b["f"][c] is not None for c in CELLS)]
    if not ok:
        return None
    return sum((b["f"][(400, 4)] + b["f"][(400, 8)]) / 2 - (b["f"][(1500, 4)] + b["f"][(1500, 8)]) / 2
               for b in ok) / len(ok)

def turns_loop_limit(blocks):  # fewer loop_limit hits at 8 is favourable: positive value
    return sum((b["h"][(400, 4)] + b["h"][(1500, 4)]) / 2 - (b["h"][(400, 8)] + b["h"][(1500, 8)]) / 2
               for b in blocks) / len(blocks)

def turns_approvals(blocks):  # more approvals at 8 is favourable: positive value (8 minus 4)
    return sum((b["a"][(400, 8)] + b["a"][(1500, 8)]) / 2 - (b["a"][(400, 4)] + b["a"][(1500, 4)]) / 2
               for b in blocks) / len(blocks)

def nearest_rank(sorted_vals, p):
    return sorted_vals[max(0, math.ceil(p / 100 * len(sorted_vals)) - 1)]

def bootstrap(blocks, reps=10000, seed=20261209):
    rng = random.Random(seed)
    est = {"tokens": [], "loop_limit": [], "approvals": []}
    n = len(blocks)
    for _ in range(reps):
        s = rng.choices(blocks, k=n)
        t = tokens_effect(s)
        if t is not None:
            est["tokens"].append(t)
        est["loop_limit"].append(turns_loop_limit(s))
        est["approvals"].append(turns_approvals(s))
    out = {}
    for k, v in est.items():
        v.sort()
        out[k] = (nearest_rank(v, 5), nearest_rank(v, 95), len(v))
    return out

def excludes_zero_favourable(lo, hi):
    return lo > 0 and hi > 0  # a degenerate [0, 0] does not exclude 0

def completed_tolerance(n_complete_blocks):  # T2-5: floor(2n/24) songs
    return (2 * n_complete_blocks) // 24

if __name__ == "__main__":
    # Synthetic planted table only (no run data): 24 blocks, true tokens effect 0.30,
    # true loop_limit effect 1.0 hit, true approvals effect 1.0; one block with an undefined f.
    rng = random.Random(1)
    blocks = []
    for i in range(24):
        f, h, a = {}, {}, {}
        for (t, k) in CELLS:
            f[(t, k)] = min(1.0, max(0.0, (0.40 if t == 400 else 0.10) + rng.uniform(-0.05, 0.05)))
            h[(t, k)] = (2 if k == 4 else 1) + rng.choice([0, 0, 1]) - rng.choice([0, 0, 1])
            a[(t, k)] = (3 if k == 4 else 4) + rng.choice([0, 1]) - rng.choice([0, 1])
        blocks.append({"f": f, "h": h, "a": a})
    blocks[5]["f"][(1500, 8)] = None
    print("point", round(tokens_effect(blocks), 6), round(turns_loop_limit(blocks), 6), round(turns_approvals(blocks), 6))
    for k, (lo, hi, m) in bootstrap(blocks).items():
        print(k, round(lo, 6), round(hi, 6), m, excludes_zero_favourable(lo, hi))
    print("tolerance at 24 blocks", completed_tolerance(24), "at 12", completed_tolerance(12))
```

### 6.2 t1_check.py (uses `newcombe_paired.py`, the RP-208 §3.1 block)

```python
import sys; sys.path.insert(0, ".")
from newcombe_paired import interval
print("golden 95%", [round(v, 6) for v in interval(20, 12, 2, 16, z=1.959964, method=10)[:2]])
for m in (10, 8):  # toy 90% table, not run data: e=20, f=8, g=2, h=10
    print("toy 90pct m" + str(m), [round(v, 6) for v in interval(20, 8, 2, 10, z=1.644854, method=m)])
```

### 6.3 Synthetic checks (2026-12-10; no run data)

- T1 code: the RP-208 golden row (20, 12, 2, 16) at 95% gives method 10 (0.056156, 0.329207), as Table III. A toy 90%
  table (20, 8, 2, 10), not run data, gives method 10 (0.018311, 0.273456) and method 8 (0.025025, 0.267412).
- T2 code on a planted table (24 blocks, true tokens effect 0.30, loop_limit effect 1.0, approvals effect 1.0, one
  block with an undefined f): point estimates 0.296834, 0.895833, 1.020833; 90% intervals tokens (0.286311,
  0.307161), loop_limit (0.6875, 1.104167), approvals (0.791667, 1.25), each excluding 0 in the favourable direction
  and containing the planted value; tolerance floor(2n/24) = 2 at 24 blocks, 1 at 12.

## 7. Release-file trace rule

- A figure is filled only from a file named in the T6 release record, and the report cites that file's sha256.
- Before reading, research re-hashes the file; a mismatch with the record means the figure is not filled and a
  handoff item goes to the lead.
- A figure whose file is not released reads "not released" and is not estimated or inferred from another lane.
- Derived figures (rates, intervals, ratios) cite every input file and the code block sha256 of §6.

## 8. RT list (non-writer review after the reports are filled)

- RT-1 Every figure cites a released file whose sha256 matches the release record.
- RT-2 Each report's lane label appears verbatim on the title and every caption.
- RT-3 Every rule applied is the one in §3-§5 at this file's committed sha256 (or a dated pre-T6 amendment).
- RT-4 Every exclusion and every missing row or block is listed with its class from §5.
- RT-5 T1 interval is method 10 at z = 1.644854 with the method-8 sensitivity row; T2 bootstrap as T2-R8.
- RT-6 Decision-rule verdicts follow T1-R7..R10 and T2-R9..R10 exactly, including the verdict sentences.
- RT-7 Cost is billed USD with booked worst cases shown and labelled.
- RT-8 No pooled figure across T1, T2, RC1 or any other lane.
- RT-9 No quality, preference or listening claim; offline diagnostics are guards only.
- RT-10 Differences from the T1 working note are listed, and the T2 field map is accepted in a dated line before use.

## Amendments

None.
