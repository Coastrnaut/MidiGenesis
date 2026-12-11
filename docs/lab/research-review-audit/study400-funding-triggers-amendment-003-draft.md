# Amendment 003 to the funding-trigger rule: DRAFT, needs owner approval

Status: draft, 2026-12-09. Not in force. Proposed before A5 and before any study call; no outcome seen. The sealed
rule (aa9786350), amendment 001 (35c4038c3) and amendment 002 (cee7b2dd0) are not edited.

Problem (option3-400-proposal.md, section "T1 grid (rev 2026-12-09c)", point 3). The pilot's D cells count in the
pilot spend P that T1 subtracts, but amendment 002's cost stop runs before them and does not see them. Amendment 002
meant that a stop could cut only D and never make T1-T4 fail. Paying for the D cells can still make T1 fail. Example:
largest S/W/S-nolock cell 0.49 USD and D cell 0.40. T1 passes before the D cells, by 2.50 USD of room. After the 10
D cells it fails by 0.62 USD. The outcome would be Release instead of Full F2 at n = 100.

Proposed rule (one added check, cost fields only):
- Before the D step, compute T1 with the spend so far plus 10 x the largest cost per cell seen so far.
- If T1 would then fail, the D step is not run. D is reported as "not run (pilot room)". T6 for D is then "not met",
  and D is not funded.
- T1-T5 are then read from the S, W, S-nolock and retest cells, as amendment 002 intended.

Effect. No threshold changes and no trigger is added. The only outcome that changes is this edge case: Release
becomes the outcome the S, W and S-nolock cells already support. That outcome is never wider than Full F2 without D.
D can only be dropped, never added.
