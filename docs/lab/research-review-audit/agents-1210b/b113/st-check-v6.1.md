# b113: ST independent check of the numbers in b105 part-1-design-v6.1
Doc-only, 2026-12-10 (EST). Reviewer role ST (statistics), not the writer of v6.1. Outcome-blind: read only
`b105/part-1-design-v6.1.md`; no run output, cells.jsonl, MidiGenesis-out or rulings file read. New code
`b113/st_check.py` (stdlib, `python -I`, exact fractions; one Monte Carlo with seed 20261210); it neither imports nor
copies b98 `stats_r8.py` or b103 `dstar_r12.py`. Output: `b113/st_check_output.txt` (30 of 30 scripted checks match).

## Summary
| # | Claim (v6.1 section) | Verdict |
|---|---|---|
| 1 | G2(a) OC table, 12 values (§12) | 12/12 match (within 0.0005) |
| 2 | Joint G1-then-G2(a) GO, 4 values (§12) | 4/4 match |
| 3 | Band (c) 2..14/16 values (§12) | match |
| 4 | G3 bound, ceiling stops (§1, §16) | match (proved; holds on the realized sample) |
| 5 | G3 bound extended to deadline stops (§1 "I") | **conditional**: true under conditions D1-D3, false without them (counterexamples); wording fix |
| 6 | Overspend (g-1) x 20U and g_max = 3 (§13) | arithmetic match; **wording fix** needed for the billed-check rule, else the bound is (g-1) x 40U and g_max = 2 |
| 7 | n_G threshold list (§14 m1) | 7/7 match |
| 8 | §14.1 C grid thresholds | no number stated in v6.1; ST values supplied below (no mismatch) |
| 9 | 16U <= 40M iff U <= 2.5M; reserve <= 24M (§12) | match; one wording note (floor U depends on X) |
| 10 | m2 bound: at most 9 unused pairs (§14) | match |
| 11 | Counts: 144/192 requests, 178 pool, 16+16+8 = 40, 24/40 (§9, §3.1, §21) | 5/5 match |

Counts: 11 claim groups; 9 match outright, 2 match in arithmetic but need corrected text (rows 5, 6); 0 numeric
mismatches.

## 1-2. G2(a) operating characteristic and joint G1 then G2(a)
Model as stated: per-song stop rate p in both arms, independent songs; G2(a) no-go iff >= k of 8 stops in either arm,
P = 1 - F_8(k-1; p)^2; G1 passes iff <= 4 of 40 in each arm, P = F_40(4; p)^2; joint GO = G1 x (1 - G2a no-go).

| p | v6 2+ no-go (claim) | v6.1 3+ no-go (claim) | P(G1 pass) | joint GO (claim) |
|---|---|---|---|---|
| 0.05 | 0.1112 (0.111) | 0.0115 (0.012) | 0.9063 | 0.8958 (0.896) |
| 0.10 | 0.3389 (0.339) | **0.0747 (0.075)** | 0.3957 | 0.3661 (0.366) |
| 0.15 | 0.5681 (0.568) | 0.1994 (0.199) | 0.0693 | 0.0555 (0.056) |
| 0.25 | 0.8653 (0.865) | **0.5396 (0.540)** | 0.0003 | 0.0001 (0.000) |

All match within 0.0005 (the §25 bar is 0.001). The "34% / 7.5% / 54%" prose matches. Notes, not mismatches:
- "power at p = 0.25" is the no-go probability when **both** arms stop at 0.25; with only one arm at 0.25 and the
  other at 0.05 it is 0.325, with one arm at 0.25 and the other at 0 it is 0.322. Suggest adding "(both arms at p)".
- At the G1 limit p = 0.10 the joint GO is 0.366: G1 alone ends the design 60% of the time. The text says "G1 does most
  of the screening"; correct, and worth stating with the number.

## 3. Band (c), pooled 2..14 of 16
Homogeneous q = 0.10 or 0.90: P(in band) = 0.4853; q = 0.50: 0.99948. Arms split around the same mean (0.05/0.15:
0.4879; 0/0.20: 0.4967). Claims "about 0.47-0.49" and ">= 0.994" match (a split can reach 0.497, so "0.47-0.50"
would cover the heterogeneous case; optional).

## 4-5. G3 bound |d* - d| <= max(t_GEN, t_P+)
**Lemma (coupling).** Let Q_a be the qualified indicator of arm a's run with the ceiling and deadline removed, S_a the
indicator that this run's trajectory would trigger a terminal non-answer stop, and suppose the capped run equals that
run's prefix up to the stop (prefix sharing), so Q*_a = Q_a (1 - S_a) pointwise. Then
P(Q*_a = 1) = P(Q_a = 1) - P(Q_a = 1, S_a = 1), hence d* - d = P(Q_P+ = 1, S_P+ = 1) - P(Q_GEN = 1, S_GEN = 1), which
lies in [-t_GEN, t_P+]; so |d* - d| <= max(t_GEN, t_P+). The same identity holds with sample counts, so with realized
shares the bound holds exactly on the sample (Monte Carlo, 2000 samples with stops correlated with Q: maximum excess
over the bound 0.000000). The algebra never uses what the stopping rule is, so the ceiling case is V.

**Does it extend to deadline stops?** Yes, but only under conditions the text does not state. The lemma needs Q*_a =
Q_a(1 - S_a); for the ceiling this follows from a pre-dispatch check that changes nothing before it fires. For the
deadline it needs:
- **D1 (no anticipation)**: no deadline-dependent quantity enters any request or harness action before the stop: no
  elapsed or remaining time in the fact block or issue text, no per-request timeout, max_tokens or retry rule computed
  from the remaining time. (The same holds for the ceiling: no remaining C in any prompt.)
- **D2 (classification)**: every halt caused by the deadline is booked as a deadline stop, including a request in
  flight when the deadline passes; §11's double-halt rule ("first in §11 order") gives this only if the harness detects
  both conditions; an in-flight request cut at the deadline must not be booked "timeout after send" (provider-side).
- **D3 (exogenous latency)**: latency is not changed by the stop itself (one worker, no retry, no resend: met by §11);
  the counterfactual "no-deadline" run uses the same latency process.

Counterexample to the unconditional claim (violates D1; `st_check.py` §3): d = 0 (both arms Q = 1 w.p. 0.60 when
unaware). GEN's fact block shows the remaining time and the model shortens answers: Q = 1 w.p. 0.40 on unstopped songs,
deadline stops 0.02, P+ stops 0. Then d* = 0.40 x 0.98 - 0.60 = -0.208, |d* - d| = 0.208 > max(t) = 0.02, and G3 does
not fire (t <= 0.10, gap 2 points). Counterexample violating D2: 0.15 of P+ songs have a final request in flight at
the deadline, booked as provider-side; t_P+ (ceiling + deadline) = 0, yet d* - d moves by 0.15 x 0.70 = 0.105.

Further caveat (both stop types): the bound is on the realized sample (counterfactual sample estimate), not on the
population quantities; realized t_a = 0.10 at 100 pairs is compatible with a population share up to 0.176 (upper
Clopper-Pearson 95%). §16 already prints the realized bound; it should say "realized".

**Corrected text, §1 line 16-18**: "|d\* - d| <= max(t_GEN, t_P+) when stopped runs share the unstopped prefix (V for
the ceiling and for the deadline, ST b113 lemma), provided no remaining-time or remaining-allowance value enters any
request or harness rule before the stop (D1) and every deadline-caused halt, including a request in flight at the
deadline, is booked as a deadline stop (D2). The bound is on the realized shares." Add to §21 item 3 or §25 Guards:
"fixture: grep of every serialized request and harness rule for elapsed/remaining time or remaining C = 0; planted
in-flight-at-deadline request booked as deadline". §16 line 289: "If it does not fire, the realized |d\* - d| <= 0.10".

## 6. Overspend bound and g_max (§13 RT-3)
Arithmetic: per block, table-priced liability kappa(S + H) <= 20U (pilot 16U); a class priced g times its table rate
gives true <= g x table, excess <= (g - 1) x 20U; total <= (400M - X) + (g - 1) x 20U <= 400M iff g <= 1 + X/(20U).
X = 60,000,000, U = 1,500,000: 20U = 30,000,000, g_max = 3 (g = 3: exactly 400,000,000; g = 3.1: 403,000,000).
**Match**, and the bound is tight. g_max grows as U falls (U is at most 1.5M only at the floor with X = 60M).

Gap: the bound needs the error caught before a **second** block spends. v6.1 says "a block does not start while the
previous block's billed check is open beyond T_b, and no spend happens while waiting". Read literally, a block may
start while the previous check is open but younger than T_b; with billing lag, block k (unchecked at its end) and
block k+1 could both spend at the wrong rate before any check closes, giving excess (g - 1) x 40U and g_max = 1 +
X/(40U) = 2 at the same numbers. **Corrected text (§13 RT-3 (ii))**: "No dispatch happens while any billed check is
open; a block does not start until the previous block's end check has closed PASS; a check still open after T_b is a
block-level halt (§11). Hence at most one block's spend is unchecked and the undetected excess is <= (g - 1) x 20U
(pilot (g - 1) x 16U)." Optional sharpening: the excess is (g - 1) x (that class's table-priced spend in the block),
which is <= (g - 1) x 20U.

## 7. n_G list (§14 m1), E_avail = 300,000,000
n_G = min(150, 10 floor(15,000,000 / U)). For each claimed boundary u, n_G(u) reaches the level and n_G(u + 1) does
not: 150 <= 1,000,000; 140 <= 1,071,428; 130 <= 1,153,846; 120 <= 1,250,000; 110 <= 1,363,636; 100 <= 1,500,000;
1,666,666 -> 90; 1,666,667 -> 80. 7/7 **match**. General: the n_G >= 100 boundary is U <= E_avail/200 = (360M - X)/200
(X = 40M: 1.6M; 60M: 1.5M; 80M: 1.4M).

## 8. §14.1 C grid (no numbers in v6.1; ST values for the registration log)
C_k = k x 50,000; U_k = ceil(kappa C_k) + rho; floor tests at E_avail = 300M (X = 60M). Largest k before W and G1:
| N (rho) | kappa | n_G >= 120 | n_G >= 100 |
|---|---|---|---|
| 3 (144) | 1 | k 24, C 1,200,000, U 1,200,144 | k 29, C 1,450,000, U 1,450,144 |
| 3 (144) | 1.25 | k 19, C 950,000, U 1,187,644 | k 23, C 1,150,000, U 1,437,644 |
| 3 (144) | 2 | k 12, C 600,000, U 1,200,144 | k 14, C 700,000, U 1,400,144 |
| 4 (192) | 1 / 1.25 / 2 | same k as N = 3 (rho 192 does not cross a 50,000 step) | same k |
Rule: n_G(k) >= 120 iff kappa C_k <= 1,250,000 - rho; >= 100 iff kappa C_k <= 1,500,000 - rho. The kappa values are
illustrations (kappa is F0b-4-owed). Nothing to correct; the step size makes each floor level a single k.

## 9. Pilot bound (§12)
40,000,000 / 16 = 2,500,000, so 16U <= 40M iff U <= 2.5M; 16 x 1,500,000 = 24,000,000. **Match.** Wording note:
"at the floor (U <= 1,500,000)" holds at X = 60M only; write "at the floor (U <= (360,000,000 - X)/200; 1,500,000 at
X = 60,000,000)".

## 10. m2 bound (§14)
E - 20U floor(E/(20U)) < 20U, and each pair needs 2U, so floor(remainder / 2U) <= 9; scanning U from 100,000 to
2,000,000 the maximum is 9. **Match** (when n_G is not capped by P; the pool-limited case is disclosed separately as
v6.1 says).

## 11. Small counts
16 windows x 3 attempts x N = 144 (N 3), 192 (N 4); pool 150 + 8 + 20 = 178; G1 profile 16 + 16 + 8 = 40; paths at or
above p90 = 16 + 8 = 24. All **match**.

## ST disposition
No numeric mismatch. Two text corrections required before the Guards/Money packets can PASS: the deadline arm of the G3
bound (state D1-D2 and "realized"; add the two fixtures), and the billed-check rule (no dispatch while a check is open)
so that (g - 1) x 20U and g_max = 3 hold as written. Optional: "(both arms at p)" on the OC table; band range 0.47-0.50.
