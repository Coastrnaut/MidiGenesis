# RP-212 deviation 001: red-team fixes, before any case ran

Date: 2026-12-10 (EST). Status: dated deviation note, written before any version was planted (task T009) and before
any send. Doc-only research record.

- Applies to: `rp212-qwen-critique-calibration.md` at commit c37055734, blob sha256
  631af69010520c562cf74709ef3ba321baffb10cd25eed7dc5ca74c2aeece7fb (unchanged at the time of writing).
- Findings from: `after-t6/review-rp208-222.md` (non-writer review) at commit 06d7ba7b4, blob sha256
  62b56bb57a5c0032edf1fd980910ae2166b31dfba363fefee313cd2e1acfcd76, §4 (212-1..212-7).
- Precedence: this note is a dated deviation beside the record's §9 amendment slot; the §9 amendment that fixes the
  runner path and the family members (handoff E2) must also follow the rules below. Where this note and the record
  differ, this note governs. The record is not edited. A later change is deviation 002, dated, committed before the
  first send.
- Outcome-blind: the author did not open rulings-2026-12-10.md, any cells file, MidiGenesis-out, any lane log, any run
  folder or output, or any E47 result, and opened, listed or searched no held-out path. No model was called. Nothing
  was built or sent. 0 USD. The only thing run was the §1 212-5 synthetic block, with `python -I` in a scratch folder.

## 1. Fixes

### 212-1 (major): family overlap rule

Added to §3. A metric may belong to several families. It counts for each family it belongs to: a finding citing it
sets the seed flag of every unit whose family contains it. The §9 amendment lists every family member by exact
registry name and lists every overlap (metric and the families it is in) before any send. Off-target flags (§4.2) are
counted as the record defines them, and the number of off-target flags that come only from an overlap metric of the
version's own family is reported beside them. No membership is decided after any reply exists.

### 212-2 (major): partial runs and identity changes

Added to §6.

- Identity: the LM Studio version, the model id and the model file sha256 recorded at the first send. A change in any
  of them stops the run. Only sends made under the first recorded identity are analysed; later sends are listed and not
  used.
- Any other stop (crash, power, machine needed elsewhere): the run resumes in the fixed send order under the same
  identity; a send already logged is never repeated, and an unlogged send is made once.
- Units left without a usable seed by a stop are "no flag" and listed, as §3 already says for a tie. The share of such
  units (of 144) is reported beside kappa, and kappa is also reported over the units with all three seeds as a
  sensitivity row.

### 212-3 (minor): whether the seed was honoured

Each send's log records "seed honoured: yes / no / unknown" (yes only when the server's response or its documented
behaviour for the recorded version shows the seed was applied). If any send is "no" or "unknown", the report calls the
three sends per version "repeat sends", calls seed agreement "repeat agreement", and states that the majority is over
repeats, not over independent seeds.

### 212-4 (minor): no pass or fail verdict

Replaces "(described, no second verdict)" in the §4.2 heading with "(described)", and adds to §4.1: "kappa and its
interval are reported; there is no pass or fail verdict on kappa or on any secondary".

### 212-5 (minor): approximate interval and a table where songs differ

The §4.1 interval is labelled "approximate (8 clusters)" wherever it is reported. Added to §4.4: table S4, where songs
differ but the totals equal S1 (72/96 positives and 6/48 negatives flagged). sha256 of the block below saved as a file
with LF line ends and a final newline: `82e1ddde3021465d9e8ddb5a9f7bd17ac9cde17b3cf95b2ecb21f0d6ef99df8a`. It imports
`rp212_stats.py` (the §4.3 block, sha256 b52825abdd871928a936cc3a5f239a5d485855205d798bd2a26f8b7d01261092, re-checked)
from the same folder.

```python
# RP-212 deviation 001, 212-5: synthetic table where songs differ (no model, no run). Imports rp212_stats.py (sha256 b52825ab...1092).
import sys; sys.path.insert(0, ".")
from rp212_stats import kappa, bootstrap_kappa
# per song: (positives flagged of 12, negatives flagged of 6); totals 72/96 and 6/48 as S1
plan = [(12, 0), (12, 0), (11, 0), (10, 1), (9, 1), (8, 1), (6, 1), (4, 2)]
units = []
for s, (pf, nf) in enumerate(plan):
    for i in range(12):
        units.append({"song": s, "label": 1, "flags": [1 if i < pf else 0] * 3})
    for i in range(6):
        units.append({"song": s, "label": 0, "flags": [1 if i < nf else 0] * 3})
print("units", len(units), "kappa", round(kappa(units), 6))
lo, hi, und = bootstrap_kappa(units)
print("bootstrap 95%", round(lo, 6), round(hi, 6), "undefined", und)
```

Result, 2026-12-10, Python 3.12.10, `python -I`: 144 units, kappa 0.571429 (as S1), approximate 95% interval
(0.334842, 0.80597), 0 undefined replicates. The even S1 spread gives (0.538462, 0.619718); with songs that differ
the interval is about six times as wide (0.471 against 0.081), so a real interval may be wide.

| Table | Hand value | Function |
|---|---|---|
| S4: songs differ, totals as S1 | kappa 4/7 = 0.571429 | 0.571429; approximate 95% (0.334842, 0.80597), 0 undefined |

### 212-6 (minor): Python version recorded

The §8 header gets "Python version: ____" (the output of `python --version` on the machine that runs `rp212_stats.py`),
filled with the result. The synthetic checks in this note ran on Python 3.12.10.

### 212-7 (minor): planting sizes and the planting seed rule

- Sizes: 2 bars ("small") and 8 bars ("large"), the two values of `critiqueFaultSizes()` at
  `src/analysis/critique_faults.cpp:150-153` (blob sha256 5b6f57a7f8a41cbf68512a2c8b93af5b0f91e7c6e0ceb697002fab4be481fbbe,
  last changed at 86727d490). Before T009 the same lines are re-read at the T6 release commit; if they differ, the
  released values are fixed in a dated line before any planting, and the change is reported.
- Planting seed for base b (1..8), class c (1..6, in the order of `critique_faults.cpp:145-146`: register_collision,
  off_key_notes, leap_insertion, density_spike, flattened_velocity, bass_non_chord_tones) and size index s (1 = 2 bars,
  2 = 8 bars): seed = 1000 x b + 10 x c + s. One planting per version; a version that cannot plant follows §6.
- Every base has at least 16 bars (§2), so both sizes fit.

## 2. Disposition table

| Finding | Severity | Disposition | Where fixed |
|---|---|---|---|
| 212-1 | major | fixed | §1, 212-1: family-overlap rule; members and overlaps listed before any send |
| 212-2 | major | fixed | §1, 212-2: partial-run rule; identity change stops the run; share of no-seed units beside kappa |
| 212-3 | minor | fixed | §1, 212-3 |
| 212-4 | minor | fixed | §1, 212-4: no pass or fail verdict |
| 212-5 | minor | fixed | §1, 212-5: "approximate (8 clusters)" label; table S4 run |
| 212-6 | minor | fixed | §1, 212-6 |
| 212-7 | minor | fixed (values named now; re-check at the T6 release commit before T009, owner research lead) | §1, 212-7 |

Counts: 7 findings (2 major, 5 minor); 7 fixed; 0 deferred; 0 rejected.
