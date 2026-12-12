# Owner disposition packet for the end of the experiments (XC-28)

**Ready to answer, 2026-12-12 15:21 EST, research lead.** The owner answered on 2026-12-12 at 17:07 EST, in the PM
session: "1 A, 2 A, 3 A". The text below is as it was asked.

## Where the experiments ended

- 42 registered offline experiments: 25 ran, 10 could not be estimated, 7 did not run. Of the 25 that ran, 18 are
  recorded as support (15 met a registered criterion; three had none), 3 found no effect and 4 went against the claim.
- "Met the registered rule" is not the same as "the claim is shown". Most of the 18 show
  something narrower than the claim's full wording (support-validity-review.md). For one of them, E50, the result
  also met the condition registered against it (3 of 83 codes), so the paper makes only a narrow claim from it.
- Claim table, from the frozen tool: 6 claim reasons hold across all 17 registered tests. The threshold set before the runs was 6, so
  it is met with no margin. A seventh reason (E50) holds only in its own family of tests and is not counted.
- **First paid study (RP-031, 30 briefs, exploratory).** The score is the share of the key, mode and metre named in the
  brief that the song has. A failed song counts 0.
  - The plans of the longer route (C) scored higher than one direct plan with at most one repair (A), because many more of A's plans were refused. (shift 0.500, 95% interval 0.100 to 0.500, adjusted p 0.0006)
  - No higher score could be shown for C than for picking the best ranked of ten plans (D), at roughly similar cost. They
    may still differ. (shift 0.000, 95% interval 0.000 to 0.500, adjusted p 0.117)
  - C scored higher than the tool route (B), but only because B failed all 30 times at its limit of two tool turns.
    (shift 1.000, 95% interval 0.600 to 1.000, adjusted p < 0.0001)
  - A gave no accepted plan in 17 of 30 briefs, D in 7 and C in 2, and each such brief counts 0. Where both arms had a
    value, the shift was 0.000 for C and A and 0.000 for C and D.
  - C always ran last, so a change at the provider could explain a difference. Only C's plan was compared, not its
    role comments. In 28 of the 30 briefs the score is in effect one check: is the song in the named key. This says nothing about how the music
    sounds, and it changes no claim grade.
- Most paid attempts failed: 736 of 1,064 counted cells gave no accepted plan or song.
- Spend: 934.212748 USD billed. The run logs total 939.321898 USD, which includes 5.109150 USD booked but not billed.
  The paid evidence lines cost 160.050544 USD.
- The results are exploratory. Nothing here is a confirmatory test or a listening result.

## Questions

### 1. Five experiments that did not produce a result

E15 (its results bundle failed to write), E32 and E44 (the analysis failed), E52 (too few independent groups for its
registered method) and E26 (never started).

- **A (recommended):** accept them as "not run" and report each reason. The registered analysis counts those that were
  planned tests at p = 1. No rerun.
- **B:** rerun after fixes. That would be a new study on changed code, reported apart, and it delays sign-off.

### 2. The sealed held-out set

E43, E63 and the unsealing feature MG-776 were not run, and the set stays sealed.

- **A (recommended):** keep it sealed for the later study, and leave MG-776 pending.
- **B:** retire E43, E63 and MG-776 for good.

### 3. A missing citation in the engineering ledger

The equivalence gate on the frozen commit 3190b5597 (run 20261209T200610Z) passed, and its hashes were checked. The
engineering ledger cites only the run on the previous candidate (20261209T185826Z, d477a5040).

- **A (recommended):** add a dated note that names the second run and its manifest hash. MG-963's pass is not changed.
- **B:** leave the ledger as it is and disclose the gap in the closeout record only.

## Already decided, no answer needed

| Item | Decision |
|---|---|
| End of the experiments | Owner, 2026-12-12 ~13:20 EST; nothing was running (rulings §174, §175) |
| Literature scope | Owner, ~13:10 EST: "dont audit the 807 pdfs", so the narrowed scope stays; 13 later contrary entries checked (4 accurate, 9 not in the archive) |
| Reproduction | Owner, ~14:15 EST: "Sign off first (Recommended)"; ~14:25 EST: Linux (WSL) runs first, then Windows, then macOS (deviation item 70). The Linux step began at about 15:30 EST. The paper gives no reproduction outcome until research has reviewed it |
| Documentation cut | Owner, 2026-12-09: all recommendations accepted |
| `neto2026.pdf` | Owner, ~13:05 EST: mark unavailable, omit the citations it cannot support |
| Publication planning, listening session | Owner, ~13:05 EST: none until after the 400 USD study; private check only, never cited |

## What your answers do not cover

- The Linux (WSL) rerun. Its result comes later and is reported apart; it can change what the paper says about repeatability.
- The held files. They go only after that rerun is reviewed and, for the closeout records, after this sign-off.
- A second close review of the filled papers by a person. None is planned; the papers say that the reviews were AI-assisted.

## Sources

Counts: [xc08-10-checks.md](xc08-10-checks.md), [rev11-limitations-register.md](rev11-limitations-register.md).
First paid study: [rp031-report-v2.md](../paper/v2/rp031-report-v2.md).
Rulings §174-§200: [rulings-2026-12-10.md](rulings-2026-12-10.md). Ledger citation: `paper/experiments.md`, Track C1
part 2.1; origin/main's ledger was searched again on 2026-12-12 and still does not name run 20261209T200610Z. Open
items: `paper/reviews.md` section 6.
