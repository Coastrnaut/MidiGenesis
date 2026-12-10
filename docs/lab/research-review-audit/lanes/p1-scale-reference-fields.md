# P1 scale-reference field list (RP-207; fixed before first use)

Written 2026-12-10 ~20:20 EST by a research agent, outcome blind (no P1 output, log result field, cells file or
rulings-2026-12-10.md read). Basis: steer.md 844e3741f §3 ("P-line cost and process fields may be used only as a
labelled scale reference from a pre-fixed field list, never to tune a design"); b134 §3 (f9c846471);
`surplus-options/p1-midi-production.md` (6a58f18c1: "Reported: song count, USD per song, wall time per song, and stops.
No quality scores").

**Fixed when the research lead commits this file.** Fixing commit: {set by the research lead at commit; every citation
of a P1 number carries this sha}. A P1 number cited before that commit, or from a field not listed here, is invalid.

**Label to carry with every cited P1 number:** "P1 scale reference, exploratory, not evidence, optimised build
65bcd68d7 + p1-stream patch". P1 is never a closeout, never pooled with any lane or study, never compared with O, P2,
P5 or frozen-ring lines, and never used to tune a design (prompts, tools, ceilings, repair rules, budgets of a study).

## Allowed fields (per segment P1-a and P1-b; never one rate across them)

| # | Field | Definition | Source type (from the lead) |
|---|---|---|---|
| 1 | Build label and binary sha256 | build string and sha of the binary the segment ran | lead's run record |
| 2 | Key | key used (key 4 only); refusal event if any | lead's key log |
| 3 | Segment and first row k | P1-a rows 1..k-1, P1-b rows k..end, and the max_tokens value of each | lead's deviation item |
| 4 | Rows sent | count of rows dispatched | lead's lane log (count only) |
| 5 | rc 0 songs | count of rows ending rc 0 with a written .mid | lead's lane log (count only) |
| 6 | rc 3 counts by failure class | counts per class; never a rate, never summed across segments as a rate | lead's lane log (counts only) |
| 7 | Spend billed and booked | billed USD (wire logs) and booked USD beside it, labelled | lead's reconciliation |
| 8 | USD per row: mean and max per cell | from billed spend | lead's reconciliation |
| 9 | Wall time per song: median and range | first dispatch to result per row | lead's lane log (times only) |
| 10 | Not run (funds) count; binary cap refusal | count and reason | lead's lane log |
| 11 | Truncated role answers | count per segment | lead's lane log (count only) |
| 12 | Start / end EST; pauses | times, with reason (PAUSE marker, watch pause) | lead's lane log |

Inventory only (labelled, not a rate): songs delivered and spend summed over P1-a and P1-b.

## Excluded

- Any musical metric, quality score or listening judgement.
- Any pooled P1 failure rate, and any per-25-row watch figure used as a rate.
- Any causal reading of P1-a vs P1-b ("the raise reduced failures by X"): the segments differ in briefs and order.
- Brief text, prompt or answer text, song content.
- Any field not in the table above.
