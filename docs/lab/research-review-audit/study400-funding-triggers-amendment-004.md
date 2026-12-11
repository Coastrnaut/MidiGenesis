# Amendment 004: corrections to amendment 003 (research, from the red team t1-grid-redteam.md)

Sealed 2026-12-09 (EST), before A5 and before any study call, with no outcome seen. Research corrections to
amendment 003 (d85fcbb1f), within the owner's approval of the guard ("Add the guard (Recommended)"). Nothing here
widens a funding outcome beyond what the owner approved. The sealed rule and amendments 001-003 are not edited; where
this text and amendment 003 differ, this text governs.

1. T6 is not changed by the guard. Amendment 003's sentence "T6 for D is 'not met'" is withdrawn. T6 keeps the value
   recorded from A5. If the D step is not run, D has no pilot cells, so its failure share is unknown. Under the sealed
   rule (section 3), unknown is not met for D's condition, and D is not added.
2. Minimum D cells. If fewer than 10 D cells have a charged USD value (for example, a cap stop inside the D step), D
   is "not run (pilot room)" and is not added.
3. Bound. The estimate u in amendment 003 uses the guard's worst-case reservation for each of the 10 D requests,
   computed with no send. If it cannot be computed without a send, P is taken as 28.00 USD (the pilot cap). The
   computation never uses `real_validation fullsong --dry-run`.
4. Stated effect, corrected. Amendment 003 does widen F2 against amendment 002, in one band only. Where the D cells
   alone would turn a pass into Release, the outcome becomes the one the S, W, S-nolock and retest cells support
   (Full F2 or H2 alone), without D. The owner approved this before A5. Under sealed section 9, no further widening
   change may be made once A5 has started.
5. Scope note. The guard uses the three-arm T1, because it runs before T3 and T4 are known. Under H2 alone it can
   therefore skip a D that the H2-alone test would have kept (about m 0.482-0.496). This is accepted.
6. Arithmetic note. In the worked edge case (m = 0.49, d = 0.40), the margin before the D cells is 3.38 USD at the
   real spend. The figure 2.50 is the margin at amendment 002's cost-stop estimate.
