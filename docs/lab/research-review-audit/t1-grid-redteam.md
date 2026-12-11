# Red team: T1 grid (rev 2026-12-09c) and amendment 003 draft

Date: 2026-12-09 (EST). Independent red team. Inputs read: the sealed rule
[study400-funding-triggers.md](study400-funding-triggers.md) (aa9786350), amendments
[001](study400-funding-triggers-amendment-001.md) and [002](study400-funding-triggers-amendment-002.md), the section
"T1 grid (rev 2026-12-09c)" and the sections "1.4" and "Pilot within the 20 USD cap" of
[option3-400-proposal.md](option3-400-proposal.md), and
[study400-funding-triggers-amendment-003-draft.md](study400-funding-triggers-amendment-003-draft.md). No run output
was read. All values are hypothetical. Nothing here edits the sealed rule or an amendment.

## 1. Method

T1 was recomputed from the sealed text (section 4, T1, and the D condition of section 5) with a new script, using
exact fractions. The grid author's scripts were not used. Same assumptions as the grid: one largest charge m for S,
W and S-nolock; D charge d; r = max(0.78, m) for every arm and D; P = 38m + 10d (option (f), every cell at its
maximum); T2-T6 met; T5's brief cap not binding.

From the sealed formula: c = 1.5m, B = 4.5m, R = 90m, K = 30r, Room = 310 - P - R - K.
With D: B_D = 4.5m + 1.5d, K_D = 40r.

## 2. Numbers: confirmed or refuted

| Claim | Result |
|---|---|
| D kept at n >= 100 (Full F2) iff 578m + 160d <= 310 - 40r, which is 278.8 at r = 0.78 | **Confirmed.** 100(4.5m + 1.5d) <= 310 - 38m - 10d - 90m - 40r gives it directly. |
| T1 (no D) holds iff 578m + 10d <= 310 - 30r (286.6 at r = 0.78) | **Confirmed.** |
| T1 limit m about 0.49 | **Confirmed.** Exact: 0.4958 at d = 0, 0.4924 at d = 0.20, 0.4889 at d = 0.40, 0.4855 at d = 0.60 (r = 0.78). At r = 1.56: 0.455 to 0.445. |
| Edge m = 0.49, d = 0.40: passes before the D cells, fails by 0.62 after | **Confirmed**, with one wording fix (finding 4). Before the D cells (P = 18.62) Room is 223.88 against 100 x B = 220.50: margin **3.38**. The 2.50 margin is at amendment 002's cost-stop estimate (P = 30m + 4.80 = 19.50). After the D cells (P = 22.62) Room is 219.88: short by **0.62**. n_fit = 90, T1 not met, Release. |
| Every row of the grid, both r values | **Confirmed.** All 24 cells (P, Room, n without D, Room_D, n with D, cost-stop result) match. |
| Break-even table (T1, D kept, n = 110 with D, n = 150 with D; both r) | **Confirmed.** n = 110 needs 623m + 175d <= 278.8; n = 150 needs 803m + 235d <= 278.8. |
| f-terms: T1 to f = 1.23, D kept to f = 1.02, n = 110 to 0.94, n = 150 to 0.73, n = 110 at r = 1.56 to 0.84 | **Confirmed.** |
| f = 1.0 case: Room_D 224.93, n = 100 with D | **Confirmed.** |
| "The 28 USD cap never binds for m <= 0.49 (P + r at most 25.4)" | **Confirmed only for d <= 0.60.** See finding 8. |

## 3. Findings on the amendment 003 draft

### Finding 1 (major): "10 x the largest cost per cell seen so far" can under-estimate D spend

The estimate uses the largest charge of S, W, S-nolock and retest cells. A D cell can cost more. Then the check
passes, D runs, and T1 fails: the exact case the draft is meant to prevent.

Counterexample (r = 0.78): m = 0.487, d = 0.52.
- Check: P = 38 x 0.487 + 10 x 0.487 = 23.376. Room = 310 - 23.376 - 43.83 - 23.40 = 219.394 >= 100 x 2.1915 =
  219.15. Passes; D runs.
- Real: P = 18.506 + 5.20 = 23.706. Room = 219.064 < 219.15. T1 fails by 0.086. Release.
- Without D: P = 18.506, T1 met at n = 100.

A second case: m = 0.48, d = 0.92 (all 10 D cells fit under 28 USD): check passes by 4.36, real T1 fails by 0.04.
A search found 946 such (m, d) pairs on a 0.001 x 0.01 grid within the 28 USD cap (m from 0.479 to 0.487).

The planned D figure (4.00 USD) is also not a bound: real D charges can exceed it.

**Safe bound: the reservation.** Section 1.4 says every reservation is at least the actual charge. So
10 x r_D bounds the D step's spend, where r_D is the largest guard reservation of the 10 D requests. It is also
loss-free: D kept by the sealed D test implies 100 x B <= 310 - P_sofar - 10 x r_D - R - K (since c_D >= 0 and the
D charges are >= 0), which is exactly the check. A search over m in [0.200, 0.519] and d in [0, 1.495] found 0
misses and 0 cases where it drops a D the sealed test would keep. The pilot cap gives a fallback bound: the guard
keeps total pilot spend at or below 28, so P = 28 is also safe (0 misses; it drops a keepable D in 7 grid cells,
all with d below 0.02).

**Fix.** Replace the first bullet of "Proposed rule" with:

> - Before the D step, compute T1 (on S, W and S-nolock, as sealed) with P = the pilot's charged USD so far +
>   10 x r_D, where r_D is the largest worst-case reservation the request guard computes for the 10 D requests
>   (section 1.4 of option3-400-proposal.md: each reservation is at least the charge). If r_D cannot be computed
>   without a send, use P = 28 USD (the pilot cap). The check reads cost and reservation fields only. Research
>   records it before the first D send; the PM re-checks it.

Note for engineering: the no-send computation must not use `real_validation fullsong --dry-run` (CLAUDE.md rule).

### Finding 2 (major): the draft sets T6 to "not met"

T6 is recorded from A5 before the paid pilot (sealed section 4). It does not depend on the pilot. Writing "T6 not
met" changes a trigger value and contradicts "no trigger is added or changed". It is also not needed: with no D
cells, D's failure share is unknown, and unknown counts as not met (sealed section 3). So D is not added by the
sealed D condition itself.

**Fix.** Replace the second bullet with:

> - If T1 would then fail, the D step is not run. D is reported as "not run (pilot room)". T6 keeps the value
>   recorded at A5. D is not added, because D's failure share in the pilot is unknown with no D cells, and unknown
>   counts as not met (sealed section 3).

### Finding 3 (major): the draft widens F2 relative to amendment 002, so timing matters

Without the guard, the edge case gives Release. With it, the same pilot gives Full F2 (or H2 alone). That is a
wider funding outcome. It also removes D's attempts from T2's "no `uncertain` in any paid arm" clause when D is
skipped, which can only help T2. Neither reads an outcome, and D itself can only be dropped. But the sealed section
9 says a change made after A5 has started "may narrow funding but never widen it". The draft's "Effect" paragraph
does not say it widens anything.

**Fix.** Replace the "Effect" paragraph with:

> Effect. No threshold changes and no trigger is added or changed. D can only be dropped, never added. Compared
> with amendment 002 alone, the check can widen the F2 outcome in one band: where the S, W and S-nolock cells meet
> T1 but the D cells would sink it, Release becomes the outcome those cells support (Full F2 or H2 alone, without
> D). A skipped D step also has no attempts that could be `uncertain` under T2. Because this widens funding, the
> amendment is valid only if the owner approves it before A5 starts (sealed section 9). If A5 has started, it is
> void and amendment 002 applies unchanged.

### Finding 4 (minor): "passes ... by 2.50 USD of room" mixes two spends

2.50 is the margin at amendment 002's estimate (P = 19.50). At the real spend before D (P = 18.62) the margin is
3.38.

**Fix.** In "Problem", replace "T1 passes before the D cells, by 2.50 USD of room." with:

> T1 passes before the D cells, by 3.38 USD of room (2.50 USD at amendment 002's step-1 estimate).

### Finding 5 (minor): a D step cut short by the cap has no minimum count

The sealed rule gives S, W and S-nolock a minimum of 8 cells. D has none. If the 28 USD cap stops the D step after,
say, 3 cells, c_D, r_D and D's failure share come from 3 cells, and D could still be added. Option (f) says "Losing
D cells drops D", but no amendment says it.

**Fix.** Add a bullet after the second one:

> - If the D step stops before all 10 D cells have a charged USD value (cap stop or any other reason), D is "not run
>   (pilot room)" and is not added. This only narrows D.

### Finding 6 (minor, accept): under H2 alone the check can drop a D that would be kept

The check runs before T3 and T4 are known, so it must use the three-arm T1. Under H2 alone the D test uses B' and
K' (no S-nolock), which is looser. In the band m from about 0.482 to 0.496 (r = 0.78, r_D = 0.78), a D that H2 alone
would keep is skipped. This is the price of protecting Full F2 from Release. No text change; add one sentence to
"Effect":

> Under H2 alone the check may skip a D that the looser H2-alone D test would have kept (largest S/W/S-nolock cell
> about 0.48-0.50 USD). That only narrows D.

### Finding 7 (info): the retest has the same exposure under amendment 002

Amendment 002's step-1 stop prices the 8 retest cells at the planning 0.60 USD, not at a bound. c_S uses only the
10 S1 cells, so a costly retest cell raises P but not c_S. A retest well above 0.60 per cell could still sink T1
after the stop passed (at m = 0.49 it needs about 0.91 per retest cell). Amendment 003's check runs after the retest
and does not cover this. No change proposed in 003. If the PM wants it closed, the same reservation bound
(8 x r_S) could gate the retest, with "skip the retest" (T3 unknown, at best H2 alone) instead of Release when only
the retest would sink T1. That is a separate amendment.

### Finding 8 (minor, grid text): the cap statement holds only for d <= 0.60

The grid's "The 28 USD cap never binds for m <= 0.49 (P + r is at most 25.4)" is true only up to d = 0.60.

**Fix.** In the grid's assumptions, replace it with:

> The 28 USD cap never binds for m <= 0.49 and d <= 0.60 (P + r is at most 25.4). At higher d it can cut D cells.

### Finding 9 (info): interaction with T6, optional

If T6 is not met at A5 close, D can never be added, yet the D step still spends up to about 4 USD and can still
sink T1. The owner could choose to skip the D step when the recorded T6 is not met. That saves money but also
widens F2 in the same way as finding 3, so it needs the same before-A5 approval. No fix required; listed as an
owner option.

## 4. Summary

- All grid numbers are confirmed: 578m + 160d <= 278.8 at r = 0.78, the T1 limit of about 0.49, and the edge case
  (fails by 0.62 after D). The "2.50" margin before D is really 3.38 at actual spend.
- The amendment 003 draft adds no trigger and changes no threshold. It sets T6 to "not met", which it should not.
- Its estimate (10 x largest cost seen) can under-estimate the D spend and miss the very case it targets. Use
  10 x r_D (fallback: P = 28). That bound is safe and drops no D the sealed test would keep.
- It widens F2 relative to amendment 002 in the edge band. It is valid only if approved before A5 starts.
