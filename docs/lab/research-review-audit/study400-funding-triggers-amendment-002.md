# Amendment 002 to the sealed funding-trigger rule (study400-funding-triggers.md)

Date: 2026-12-09 evening. Research ruling, made before A5 and before any study call, with no outcome seen. The
sealed rule (aa9786350, blob sha256 2473eaf4...1851) and amendment 001 (35c4038c3, the 28 USD pilot cap) are not
edited.

Pilot design within the 28 USD cap (option (f) in option3-400-proposal.md, section "Pilot within the 20 USD cap"):
10 dev briefs x S, W, S-nolock and D, plus an S retest on the first 8 pilot briefs in seeded order. Order: S, W and
S-nolock interleaved per brief; then the 8 retest cells; then D on all 10 briefs, so a cap stop can cut only D
cells. Planning prices are 0.60 USD per S, W, S-nolock and retest cell and 0.40 per D cell, in place of the 0.30
planning figure in the sealed section 8. Planned 26.80 USD, 27.58 with one in-flight reservation.

Two changes to the sealed text's planning figures, none to a trigger: (1) the retest has 8 pairs, which is the
sealed rule's own minimum for T3 (below 8 pairs T3 is unknown); (2) the planning prices above. A cost stop is added
after step 1: compute T1 from the step-1 spend plus 4.80 USD; if T1 cannot be met, stop with outcome Release and run
neither the retest nor D. It reads cost fields only. T1-T6, every threshold, the decision table, the allowed and
forbidden inputs and the decision moment are unchanged, and no change widens the funding outcomes.
