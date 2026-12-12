# Owner disposition packet for the end of the experiments (XC-28)

**Draft, 2026-12-12 afternoon, research lead. Not ready to answer:** the claim tables (XC-12) and the first paid
study's report (XC-13) have not been produced yet. Anything they change is added before this goes to the owner through
the PM. Answer with the number and a letter, for example "1 A, 2 A".

## Where the experiments ended

- 42 registered offline experiments: 25 ran, 10 could not be estimated, 7 did not run. Of the 25 that ran, 18 met
  their registered rule for support, 3 found no effect and 4 went against the claim.
- "Met the registered rule" is not the same as "the claim is shown". One of the 18 (E04) carries no evidence; see
  question 2.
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

### 2. E04, the planted-motif check

Its recorded result is support with perfect recall. The analysis compares each planted copy with its whole source song,
so it scores 1.0 whatever the motif finder does (found in RP-372; fix is MG-3442).

This also affects the overall threshold set before the runs: at least six claim reasons newly backed. The count is
exactly six with E04 and five without it. So the threshold is met only by counting a result that shows nothing.

- **A (recommended):** leave the frozen record alone, print "carries no evidence" beside it everywhere, and claim no
  recall or false-positive rate from it. Report the count as six, say in the same place that it is five without E04,
  and do not present the threshold as met in the abstract or conclusion (ruling §178).
- **B:** also rerun it after the fix, as a separate later study.

### 3. The sealed held-out set

E43, E63 and the unsealing feature MG-776 were not run, and the set stays sealed.

- **A (recommended):** keep it sealed for the later study, and leave MG-776 pending.
- **B:** retire E43, E63 and MG-776 for good.

### 4. A missing citation in the engineering ledger

The equivalence gate on the frozen commit 3190b5597 (run 20261209T200610Z) passed, and its hashes were checked. The
engineering ledger cites only the run on the previous candidate (20261209T185826Z, d477a5040).

- **A (recommended):** add a dated note that names the second run and its manifest hash. MG-963's pass is not changed.
- **B:** leave the ledger as it is and disclose the gap in the closeout record only.

### 5. Reproduction before or after sign-off

The agreed order is Windows, then Linux, then macOS, all on the frozen commit at 0 USD. None has run. The current rule
puts all three before sign-off. Sign-off in turn releases the second half of the documentation cleanup.

- **A (recommended):** keep the rule. It follows your instruction today not to skip the order.
- **B:** sign after the Windows step and list Linux and macOS as owed. This frees the cleanup sooner, but the record is
  signed without a check on a second computer.

## Already decided, no answer needed

| Item | Decision |
|---|---|
| End of the experiments | Owner, 2026-12-12 ~13:20 EST; nothing was running (rulings §174, §175) |
| Literature scope | Owner, ~13:10 EST: narrowed scope accepted; 13 later contrary entries checked (4 accurate, 9 not in the archive) |
| Documentation cut | Owner, 2026-12-09: all recommendations accepted |
| `neto2026.pdf` | Owner, ~13:05 EST: mark unavailable, omit the citations it cannot support |
| Publication planning, listening session | Owner, ~13:05 EST: none until after the 400 USD study; private check only, never cited |

## Still owed before this is sent

| Item | Waits on |
|---|---|
| Claim tables and family-adjusted results | XC-12, after closeout/records merges to main |
| First paid study's report | XC-13 |
| Filled manuscript and its review | XC-20, XC-21, XC-25 |
| End custody in the results repository | The lead's commit and branch for MidiGenesis-out |

## Sources

Counts: [xc08-10-checks.md](xc08-10-checks.md), [rev11-limitations-register.md](rev11-limitations-register.md).
Rulings §174-§178: [rulings-2026-12-10.md](rulings-2026-12-10.md). Ledger citation: `paper/experiments.md`, Track C1
part 2.1; origin/main's ledger was searched again on 2026-12-12 and still does not name run 20261209T200610Z. Open
items: `paper/reviews.md` section 6.
