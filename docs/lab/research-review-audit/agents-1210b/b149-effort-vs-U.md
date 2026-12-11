# b149: effort "medium" (L6) vs U and the 1,293,103 edge (design v6.5, X 60,000,000, dev pot r 2)

Doc-only, outcome-blind. Sources: `b105/part-1-design-v6.5.md` §9, §10, §13, §13.2, §14, §14.1, §16, §21, §23a (F1-F8),
Appendix Z. Exact integers, `python -I` (stdlib, Fraction). No run outputs read; no RC1 figures beyond the two disclosed.

## Plain summary for the owner
1. U is not an estimate of what a song will cost. It is a funded worst case: U = ceil(kappa x C) + 144, where C is the per-song allowance.
2. Effort does not appear in that formula. C is chosen from a fixed grid so that U fits under the edge, and kappa comes only from the price list. So medium effort keeps U at or below 1,293,103 by construction, and n_G stays 100.
3. Effort changes what a song actually spends and how often it hits its limits. Medium thinks more than low, which means more output tokens, more replies cut off at 3,000 tokens, slower replies and more songs stopped at C.
4. So the risk with medium is not "U over the edge". The risk is that G1 (at most 4 of 40 terminal stops per arm) or the dev rounds fail at the C the edge allows. That is a no-go under §14.1 step (3).
5. The figures O 48.68 USD / 80 songs and P1 about 1 USD per song are averages from other task shapes. They are not worst-case bounds and cannot be compared with U.

## How U is determined (v6.5 §13, F6, F8, F5)
- **U = ceil(kappa x C) + rho**, rho = 144 (one micro-USD per admissible request, 16 x 3N at N = 3). The table row says
  U is the "funded per-cell bound". It is a cap-based worst case, enforced by the cell stop "B_ue committed + w_ue(next) > C".
  It is not an expected cost.
- **kappa** = max(1, max over priced classes c of price_c / the rate B_ue applies to c), from the dated price receipt.
  Thinking tokens are billed as output tokens, so effort adds no priced class and cannot change kappa.
- **C** is picked from a grid, not from tokens: C_k = k x 50,000. C_dev = the largest C_k with U_k <= (360,000,000 - X)/(200 + 2sr)
  = 1,293,103 (F8). G1 then runs at C_dev or a smaller C (F5).
  So U_dev <= 1,293,103 whenever any grid step fits, which needs kappa < 1,292,959/50,000 (about 25.9).
  Examples (`python -I`): kappa 1 gives C_dev 1,250,000 and U 1,250,144. kappa 5/4 gives 1,000,000 and U 1,250,144. kappa 3/2 gives 850,000
  and U 1,275,144. kappa 2 gives 600,000 and U 1,200,144. In every case n_G = 100 (at kappa 1: D 40,004,608, E_avail 259,995,392).
- **Token caps (F4) and W do not set U.** The F4 output cap is 16 x 3N x 3000 = 432,000 tokens. The F4 input cap is the sum of the
  proven per-request input bounds. Both are backstops that "never bind before C" (§9 rows 9-10, §10), and a trip is a driver fault.
  W is the sum of w_ue at max_tokens and maximum size. It is disclosure only and is used only to end the grid.
  w_ue(r) uses output at max_tokens = 3000 whatever the effort.
- **Inputs effort can change**: none of kappa, C grid, rho (N = 3, 144 requests), max_tokens 3000, the F4 caps or W.
  Every one of these is fixed by the price receipt, the owner literals or the binary.
  Effort enters only realised quantities. (i) Thinking tokens count inside each response's max_tokens and are billed as output,
  so realised B_ue per request goes up. (ii) Thinking can use up the 3000 tokens before the answer ends: a truncated answer is an
  answer defect, which leads to a repair, uses N and the windows, and is never a ceiling stop by itself. (iii) Replies get slower, which
  feeds the F1 deadline and the F2 latency timeouts.

## (1) Medium vs another effort: what changes
- **U, kappa, C_dev, D, E_avail, n_G, g_max: no change at all** for any effort value (low/medium/high/xhigh/max).
  They are fixed at the price receipt and H2 (§13 "never recomputed after H2").
- **What changes**:
  - Realised spend per song (S). Higher effort means more songs reach C, i.e. ceiling stops (Q = 0, counted in t_a, G1, G2, G3).
  - max_tokens truncations. These lead to repairs and N-exhausted attempts (L-N, §16), and then assigned-policy failures once repairs run out.
  - Latency. This means more F1 deadline and F2 timeout stops. The F1/F2 values come from a profile taken from other task shapes and
    max_tokens (L-profile, §16). If that profile was taken at a different effort, F2 is stated against the wrong latency
    distribution. Check: log the effort of the profile source in the extraction log.
  - Medium is the API default for the newest Opus. Set it explicitly anyway: §9 row 1 needs it to be identical in both arms.
    Thinking cannot be switched off on that model, so §9 "thinking" means adaptive thinking in both arms.
    Confirm both with the F0b-5 documentation receipt.
- **Where it bites**: §14.1 picks the largest grid C <= C_dev. Medium effort uses more of C than low does. So G1's at-most-4/40
  test and the dev rounds (§21 item 2) are more likely to fail at the C the edge allows. Two failed G1 receipts mean no-go
  under §14.1 step (3).

## (2) The disclosed exploratory facts
- O: 48.68 USD for 80 songs. P1: about 1 USD per song. Both are average realised spend from other task shapes, settings and
  lanes, not worst-case bounds. U is a worst case per cell, so neither figure can be compared with U or used to place U
  relative to the edge. At most they give a rough sense of typical realised spend against C. They say nothing about the tail
  that G1's 4/40 measures. No further RC1 numbers are used here.

## (3) Consequence table
Under F8 and F5, U at the receipt cannot exceed the edge. Only two things could produce that case: a C chosen above C_dev,
which the rule forbids, or an m17 price rise after H2, which is a study-level halt with no recomputation.
If U did exceed the edge, n_G would be 90 at 1,293,104, below the floor, so no-go.
The real failure path is G1 or dev failing at C_dev. Options, all owner literals before H1 and the F0b-4 receipt:

| Situation | Result | Option that restores 100 pairs | Trade-off |
|---|---|---|---|
| U_dev <= 1,293,103 (always, by F8 at kappa < ~25.9) | n_G 100 funded | none needed | effort risk sits in G1/dev, not money |
| G1 > 4/40 terminal stops at C_dev (both receipts) | no-go (§14.1 (3)) | effort **low** (b47 recommendation) | less thinking per request; outcome-blind choice, must be the L6 literal before H1 |
| same | no-go | lower per-song caps (F4, max_tokens) | **does not help**: these caps never set U, and a lower max_tokens adds truncations |
| same | no-go | Appendix Z (a') X 25,200,000, r 1, edge 1,550,000 | C_dev up to 1,500,000 at kappa 1; g_max 1.84; X thinned by 34,800,000 |
| same | no-go | (b') s 4, r 1, X 37,600,000, edge 1,550,000 | g_max 2.25; dev check weakened (pass >= 1 of 4 per arm) |
| same | no-go | (c') pilot pot 16U, r 1, X 40,400,000, edge 1,550,000 | g_max 2.34; needs the §13.1 amended E_avail formula; X thinned |
| m17 price rise after H2 | study-level halt (§11) | none inside this design | new prospective design or keep the money |
The edge 1,550,000 variants raise C_dev by 250,000 at kappa 1 (1,250,000 to 1,500,000). In return they reduce X and lower g_max
(each -0.35 to -0.39 against its own base option). Every variant costs dev rounds (r 2 to r 1), which is weaker evidence before G1.
None restores 120 pairs.
Side note (for ST): step (1) holds D at C_dev, so 120 pairs need U_k <= floor(E_avail/240), which is 1,083,314 at kappa 1.
§14's 1,102,941 is the bound at U = U_dev (D = 32U). Both statements are correct, but they bound different things.
