# b11: Newcombe 1998 paired method 10, which phi (rulings §34 G1)

Status: research check, 2026-12-10 (about 11:30 EST). Doc-only. No run output was read. The only T1 numbers used are
the published 2 x 2 table and interval in t1-report.md.

## Verdict

- **Method 10 uses the continuity-corrected phi.** It reproduces 17 of the 18 Table III rows to the printed four
  digits. The plain-phi variant reproduces only 7 of the 18 method-10 rows. Plain phi is method 8 by definition, and it
  reproduces all 18 printed method-8 rows. So b2's reading is right and b4's (a) is wrong.
- The one row that neither variant matches is (e, f, g, h) = (1, 97, 1, 1). There eh < fg, so the correction cannot
  apply and method 10 equals method 8 by definition. The computed lower limit is 0.873672, printed as 0.8737 for
  method 8 and 0.8736 for method 10. This looks like a print or rounding slip in the paper. It is not evidence for any
  other variant. Do not use the row's method-10 lower limit as an exact golden.
- **The repo implements method 8, not method 10, while labelling it method 10.**
  - `scripts/experiments/stats.py:558-578` (`paired_risk_difference`, method id `newcombe_paired_score`). The docstring
    at line 562 says "method 10; plain phi". Line 572 computes `phi = (a * d - b * c) / math.sqrt(den) if den > 0 else 0.0`
    with no correction.
  - `src/analysis/experiment_stats_proportion.cpp:220-242` (`pairedRiskDifference`, the C++ port). Line 234 computes the
    same plain phi.
  - `tools/evidence` has no Newcombe code (grep finds nothing).
  - `tests/r6/stats/test_effects.py:122-133` checks the paired function against a hand formula that uses the same plain
    phi, so it cannot catch this. The published-value check at lines 102-105 covers only the independent-proportions
    method (`risk_difference`), not the paired one.
- **T1's interval (0.208, 0.420) was computed with plain phi (method 8), not method 10.**
  - T1 table (t1-report.md, lines 20-29): both ok 34, tools only 20, direct only 1, neither 5; n = 60; tools minus
    direct = +0.317; 90%, z = 1.644854.
  - Plain phi (method 8): phi = 0.281718; interval (0.207473, 0.419933).
  - Corrected phi (method 10): eh - fg = 170 - 20 = 150 > n/2 = 30, so the numerator is 120; phi = 0.225374; interval
    **(0.203371, 0.422641)**, which is (0.203, 0.423) to three digits.
  - Only the plain variant gives the upper 0.420. Its lower limit 0.207473 rounds to 0.207, not 0.208. The printed
    0.208 is consistent with rounding 0.2075 (four digits) up again to three digits. Research's T1 script is not
    committed in the repo (no file found), so the rounding path cannot be confirmed.
  - Under G1 the T1 interval must be recomputed as (0.203, 0.423) and the change disclosed. T1's verdicts do not change:
    the lower limit 0.203 is still above -0.10 (criterion b) and above 0.
- Effect on later lines: T1b, RR and O intervals, and the 400 USD study's `newcombe_paired_score` at 95%, all inherit
  method 8 until the code changes. G1 says the golden check runs before any T1b, RR or O interval, so the check fails on
  the current code. Research's own analysis script must use the corrected phi. The stats.py and C++ functions need an
  engineering fix: add the correction, or rename the method id to method 8 and add a method-10 function. Their goldens
  should be the Table III rows below.

## Source read

- Newcombe RG. Improved confidence intervals for the difference between binomial proportions based on paired data.
  Statistics in Medicine 1998;17:2635-2650. doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C.
- Copy read: https://www.site.uottawa.ca/~nat/Courses/csi5388/Newcombe.1998.pdf (the copy a8 cites, line 280). It is a
  135.9 KB PDF, sha256 90a3a04944c41bebde4d92d4b9cce9c77f3b67f407433b7a103bebc35e0d0f87. Text was extracted with
  pdftotext -layout in the session scratchpad. It is not cached in docs/lab/pdf: that folder holds no Newcombe 1998
  paired copy.
- Pages:
  - p. 2636: Table I notation.
  - p. 2638: section 4, the phi substitution and the reason for the correction.
  - p. 2639: method definitions 8, 9 and 10.
  - p. 2640: Table II, methods 1-7 only. It has no method-10 values, so it cannot decide G1.
  - pp. 2641-2642: Table III and its continuation, methods 8, 9 and 10.
- The paper has ten methods. There is **no method 11**. The b4 note "the adjusted numerator belongs to the corrected
  variant, method 11" has no basis in this paper. (Method 10 of the eleven belongs to the independent-proportions paper,
  Stat Med 17:873-890. That is a different paper.)

## Definition text for the rulings (p. 2639; short quotes only)

- Cells: e (both +), f (first + only), g (second + only), h (both -); n = e + f + g + h. The estimate is (f - g)/n.
- Method 8: L = theta - delta and U = theta + epsilon.
  - delta = sqrt(dl1^2 - 2 phi dl1 du2 + du2^2) and epsilon = sqrt(du1^2 - 2 phi du1 dl2 + dl2^2).
  - dl1 = p1 - l1 and du1 = u1 - p1, where (l1, u1) are the Wilson score limits for p1 = (e + f)/n with no correction.
  - dl2 and du2 come the same way from p2 = (e + g)/n.
  - phi = (eh - fg)/sqrt((e+f)(g+h)(e+g)(f+h)). The paper says phi is 0 "if this denominator is 0".
- Method 10, quoted in full: "as method 8 above, but with the numerator of [phi] replaced by max(eh-fg-n/2, 0) if
  eh>fg".
- Rules that follow:
  - **Margin-zero rule:** phi = 0 when any of e+f, g+h, e+g or f+h is 0 (the denominator is 0). This holds for methods 8
    and 10. A zero cell with all margins positive does not set phi to 0. Section 4 (p. 2638) loosely says to substitute
    0 "in the event of one or more zero cells", but the printed tables follow the p. 2639 definition. In row
    (35, 14, 0, 1), g = 0 but the margins are positive, and methods 8 and 10 differ.
  - **Negative phi:** used as computed. When eh <= fg the numerator stays eh - fg, with no correction and no truncation.
    The correction applies only when eh > fg. It reduces the numerator by n/2 and floors it at 0, so a positive phi can
    become 0 but never negative. A symmetric version (adding n/2 when eh < fg) matches only 14/18 rows. It fails
    (36, 12, 2, 0), (2, 97, 1, 0), (1, 97, 1, 1) and (0, 29, 1, 0), so it is ruled out.
  - **No truncation is needed.** Newcombe states that only methods 1 and 2 can leave [-1, 1]. The repo's clamp is
    harmless.
  - **z values:** 1.959964 (95%, the paper's tables) and 1.644854 (90%). Every result below is the same at
    z = 1.96 and at z = 1.959964 to four digits.

## Table III check (95%, z = 1.959964)

The printed values are from Table III, pp. 2641-2642. In the extracted text the three limits of each row are listed
in method order 8, 9, 10. The "plain" column is method 8's formula; the "corrected" column is method 10 as defined.
Values are rounded to four digits.

| e, f, g, h | printed m8 | printed m10 | plain phi: limits (phi) | corrected phi: limits (phi) | m10 match: plain / corrected |
|---|---|---|---|---|---|
| 36, 12, 2, 0 | 0.0569, 0.3404 | 0.0569, 0.3404 | 0.0569, 0.3404 (-0.1147) | 0.0569, 0.3404 (-0.1147) | yes / yes |
| 20, 12, 2, 16 | 0.0618, 0.3242 | 0.0562, 0.3292 | 0.0618, 0.3242 (0.4969) | 0.0562, 0.3292 (0.4550) | no / yes |
| 18, 12, 2, 18 | 0.0618, 0.3239 | 0.0562, 0.3290 | 0.0618, 0.3239 (0.5000) | 0.0562, 0.3290 (0.4583) | no / yes |
| 36, 14, 0, 0 | 0.1528, 0.4167 | 0.1528, 0.4167 | 0.1528, 0.4167 (0, margin) | same | yes / yes |
| 35, 14, 0, 1 | 0.1573, 0.4149 | 0.1461, 0.4175 | 0.1573, 0.4149 (0.2182) | 0.1461, 0.4175 (0.0623) | no / yes |
| 18, 14, 0, 18 | 0.1504, 0.3910 | 0.1441, 0.3963 | 0.1504, 0.3910 (0.5625) | 0.1441, 0.3963 (0.5191) | no / yes |
| 2, 97, 1, 0 | 0.8721, 0.9854 | 0.8721, 0.9854 | 0.8721, 0.9854 (-0.5715) | same | yes / yes |
| 1, 97, 1, 1 | 0.8737, 0.9850 | **0.8736**, 0.9850 | 0.8737, 0.9850 (-0.4898) | same | no / no (print slip, see verdict) |
| 0, 29, 1, 0 | 0.6666, 0.9882 | 0.6666, 0.9882 | 0.6666, 0.9882 (-1.0000) | same | yes / yes |
| 2, 98, 0, 0 | 0.9178, 0.9945 | 0.9178, 0.9945 | 0.9178, 0.9945 (0, margin) | same | yes / yes |
| 1, 98, 0, 1 | 0.9174, 0.9916 | 0.9171, 0.9916 | 0.9174, 0.9916 (0.0101) | 0.9171, 0.9916 (0, floored) | no / yes |
| 0, 30, 0, 0 | 0.8395, 1.0 | 0.8395, 1.0 | 0.8395, 1.0000 (0, margin) | same | yes / yes |
| 54, 0, 0, 0 | -0.0664, 0.0664 | -0.0664, 0.0664 | -0.0664, 0.0664 (0, margin) | same | yes / yes |
| 53, 0, 0, 1 | -0.0640, 0.0640 | -0.0729, 0.0729 | -0.0640, 0.0640 (1.0000) | -0.0729, 0.0729 (0.4906) | no / yes |
| 30, 0, 0, 24 | -0.0074, 0.0074 | -0.0358, 0.0358 | -0.0074, 0.0074 (1.0000) | -0.0358, 0.0358 (0.9625) | no / yes |
| 29, 0, 0, 25 | -0.0049, 0.0049 | -0.0354, 0.0354 | -0.0049, 0.0049 (1.0000) | -0.0354, 0.0354 (0.9628) | no / yes |
| 28, 0, 0, 26 | -0.0025, 0.0025 | -0.0352, 0.0352 | -0.0025, 0.0025 (1.0000) | -0.0352, 0.0352 (0.9629) | no / yes |
| 27, 0, 0, 27 | 0.0, 0.0 | -0.0351, 0.0351 | 0.0000, 0.0000 (1.0000) | -0.0351, 0.0351 (0.9630) | no / yes |

Totals: corrected phi 17/18 method-10 rows; plain phi 7/18 method-10 rows and 18/18 method-8 rows.

Suggested goldens for the G1 check, where methods 8 and 10 differ:
- (20, 12, 2, 16): corrected numerator.
- (35, 14, 0, 1): a zero cell with positive margins.
- (1, 98, 0, 1): the numerator is floored at 0.
- (27, 0, 0, 27): method 8 gives a zero-width interval and method 10 does not.

Add (54, 0, 0, 0) and (0, 30, 0, 0) for the margin-zero rule, and (2, 97, 1, 0) for negative phi. Do not use the
method-10 lower limit of (1, 97, 1, 1).

## Method

- Arithmetic only: `python -I` on scratch scripts, with no repo imports.
- Wilson limits use the closed form (p + z^2/2n +/- z sqrt(p(1-p)/n + z^2/4n^2)) / (1 + z^2/n).
- Table II was read only to confirm that it holds no method-10 values.
- a8 section 2, row 1 lists method-10 values that agree with the printed Table III values above.
