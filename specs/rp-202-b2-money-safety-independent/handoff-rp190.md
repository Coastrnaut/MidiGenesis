# Handoff to RP-190 (design owner): premises not stated in design v6.5

1. P5, cell stop counts held requests: v6.5:280 says "stop when B_ue committed + w_ue(next) > C". The per-cell bound U
   (L7) needs "committed" = settled B_ue plus w_ue of every unsettled (held or uncertain) request of the cell. b98 part 3
   relation (c) states it; v6.5 does not. Proposed wording at v6.5:280: "B_ue committed (settled B_ue plus w_ue of every
   unsettled request of the cell)".
2. P3, lock on process death: steer §9 states one writer per path with the lock held across check, append and flush,
   but no source says the lock of a killed holder is released and the journal is replayed before the next check.
3. §21 item 3 (v6.5:525-538) names no fixture for four steer §9 classes: disk full, corrupt journal, killed child,
   overflow. Proposed: add them to the F0b-3/4 list.
None of these changes a number; each is a premise the ST proof states openly.
