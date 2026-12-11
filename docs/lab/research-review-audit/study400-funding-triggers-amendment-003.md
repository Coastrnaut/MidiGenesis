# Amendment 003 to the sealed funding-trigger rule (study400-funding-triggers.md)

Sealed 2026-12-09 (EST), before A5 and before any study call, with no outcome seen. Owner approval, relayed verbatim
by the PM session on 2026-12-09: "Add the guard (Recommended)". The draft was
study400-funding-triggers-amendment-003-draft.md (ebbacb814). The sealed rule (aa9786350), amendment 001 (35c4038c3)
and amendment 002 (cee7b2dd0) are not edited.

Problem. The pilot's D cells count in the pilot spend P that T1 subtracts. Amendment 002's cost stop runs before them
and does not see them. So paying for the D cells could make T1 fail, although amendment 002 intended that a stop could
cut only D (option3-400-proposal.md, "T1 grid (rev 2026-12-09c)", point 3).

Rule (one added check; it reads cost fields only):
- Before the D step, compute T1 with P equal to the spend so far plus 10 x u. u is the larger of two values: the
  largest charged cost of any pilot cell so far, and the worst-case reservation of one D request as the route
  computes it before sending. So the estimate is never below the real D spend.
- If T1 would then fail, the D step is not run. D is reported as "not run (pilot room)". T6 for D is "not met", and
  D is not funded.
- Otherwise the D step runs as amendment 002 orders. T1 is then computed on the actual P as sealed.
- T1-T5 are read from the S, W, S-nolock and retest cells, as amendment 002 intended.

Effect. No threshold changes and no trigger is added. D can only be dropped, never added. The only outcome that
changes is the edge case where the D cells alone would turn a pass into Release; there, the outcome is the one the
S, W, S-nolock and retest cells support, without D.
