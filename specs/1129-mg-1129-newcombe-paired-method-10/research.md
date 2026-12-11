# Research: MG-1129

## R1 Method definitions
- Decision: method 8 = plain phi (ad - bc)/sqrt(margin product); method 10 = numerator max(ad - bc - n/2, 0) when
  ad > bc, else ad - bc; phi 0 when the margin product is 0. Both use uncorrected Wilson limits of both marginals.
- Rationale: Newcombe 1998 (Stat Med 17:2635-2650) p. 2639; research b11 reproduces 17/18 Table III method-10 rows with
  this definition and 18/18 method-8 rows with plain phi. A symmetric correction (adding n/2 when ad < bc) is ruled out
  (14/18).
- Alternatives: fix the existing function in place (rejected: §36.4 frozen parity, RC1 reported as computed).

## R2 Method id
- Decision: keep `newcombe_paired_score` for method 8; new id `newcombe_paired_score_m10`; TOST ids
  `newcombe_paired_score_tost` (8, unchanged) and `newcombe_paired_score_m10_tost`.
- Rationale: the old id names no method number and is in recorded captures (tests/r6/stats/r7/captures, runtime pins);
  renaming would change default outputs.
- Alternatives: rename to `..._m8` with an alias (rejected: changes bytes of every paired proportion output).

## R3 Caller routing
- Decision: both callers keep method 8 by default and accept `newcombe_method` 10 (brief item 6: both options, defaults
  unchanged). The studio option is validated (integer 8 or 10, paired form only) and not echoed.
- Rationale: post-RC1 protocols need method 10 reachable through the command; the command is also the C++ parity
  surface used by `governance.r6_stats_parity`.

## R4 Golden derivation
- Decision: exact rationals for counts, proportions, the phi numerator and the margin product; Python `decimal` at 60
  significant digits for the square roots (Wilson root, sqrt of the margin product, delta, epsilon); z =
  1.959963984540054 (the package's and the oracle's double value of Phi^-1(0.975)). Script: no repository import.
- Check: results equal b11's table and §36's recomputation ((20,12,2,16): m10 0.056156..0.329207, m8
  0.061805..0.324162; T1 (34,20,1,5) at 90%: m10 0.203371..0.422641).

## R5 Oracle
- Decision: one oracle helper with a `corrected` flag behind two oracle methods; `newcombe_paired_score` = method 10
  (§36 goldens + n = 0), `newcombe_paired_score_m8` = method 8 (the five former goldens relabelled + Table III method-8
  anchors); METHODS 32 -> 33; existing parity rows on the default command move to `newcombe_paired_score_m8`; new
  parity entries with `newcombe_method` 10 compare against `newcombe_paired_score`.
- Rationale: brief item 5; three-way parity keeps covering the unchanged product function.
