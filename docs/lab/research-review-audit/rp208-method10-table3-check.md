# RP-208: method 10 independent check against Newcombe 1998 Table III

Status: reference fixed, comparison waiting. Doc-only research record, 2026-12-10 (EST). Spec:
`specs/rp-208-method-10-independent-check/`. The research values below are fixed at the commit that adds this file,
before any MG-1129 code, golden or log was read. Method 8 stays the RC1 method (steer.md 844e3741f §8).

Outcome-blind: no run folder, cells file, lane-log result field or rulings-2026-12-10.md was read; the holdout was
pruned from every search. Nothing was built, run, sent or downloaded. Only the published Table III inputs are used.

## 1. Sources and limits

- Newcombe RG. Improved confidence intervals for the difference between binomial proportions based on paired data.
  Statistics in Medicine 1998;17(22):2635-2650. doi:10.1002/(SICI)1097-0258(19981130)17:22<2635::AID-SIM954>3.0.CO;2-C.
- Definitions: p. 2639 (methods 8, 9, 10). Printed limits: Table III, pp. 2641-2642.
- **Transcribed in b11; PDF not cached.** The printed values are b11's transcription
  (`agents-1210b/b11-newcombe-method10-check.md`, from a copy with sha256
  90a3a04944c41bebde4d92d4b9cce9c77f3b67f407433b7a103bebc35e0d0f87). `docs/lab/pdf` holds no copy of this paper, and
  this feature downloads nothing. A re-check against a cached copy is task T012 (blocked).

## 2. Definitions (p. 2639)

- Cells: e (both +), f (first + only), g (second + only), h (both -); n = e + f + g + h; estimate (f - g)/n.
- Method 8: L = theta - sqrt(dl1^2 - 2 phi dl1 du2 + du2^2), U = theta + sqrt(du1^2 - 2 phi du1 dl2 + dl2^2), with
  Wilson score limits (no correction) for p1 = (e + f)/n and p2 = (e + g)/n, and
  phi = (eh - fg)/sqrt((e+f)(g+h)(e+g)(f+h)).
- Method 10: as method 8, with the phi numerator replaced by max(eh - fg - n/2, 0) if eh > fg.
- Margin-zero rule: phi = 0 when the denominator is 0 (any of e+f, g+h, e+g, f+h is 0), in both methods.
- Negative phi (eh <= fg): used as computed; no correction.
- z = 1.959964 (95%, the paper's tables).

## 3. Reference values

### 3.1 Research function (written from section 2 only; imports nothing from the repository)

sha256 of the block below saved as a file with a final newline:
`a128a30cf157277aa6854114d24d9d8d0a021bb389b4ca0e3dd96a0ae3fc1cc6`. Run: `python -I newcombe_paired.py`.

```python
# RP-208 research reference: Newcombe (1998) paired-difference score intervals, methods 8 and 10.
# Written from the paper's p. 2639 definitions only; no repository code imported or read.
import math, sys

def wilson(x, n, z):
    p = x / n
    c = (p + z*z/(2*n)) / (1 + z*z/n)
    h = z * math.sqrt(p*(1-p)/n + z*z/(4*n*n)) / (1 + z*z/n)
    return c - h, c + h

def interval(e, f, g, h, z=1.959964, method=10):
    n = e + f + g + h
    p1, p2 = (e + f) / n, (e + g) / n
    l1, u1 = wilson(e + f, n, z)
    l2, u2 = wilson(e + g, n, z)
    den = (e + f) * (g + h) * (e + g) * (f + h)
    num = e*h - f*g
    if method == 10 and num > 0:
        num = max(num - n/2, 0)
    phi = num / math.sqrt(den) if den > 0 else 0.0
    dl1, du1, dl2, du2 = p1 - l1, u1 - p1, p2 - l2, u2 - p2
    theta = (f - g) / n
    delta = math.sqrt(max(dl1*dl1 - 2*phi*dl1*du2 + du2*du2, 0.0))
    eps = math.sqrt(max(du1*du1 - 2*phi*du1*dl2 + dl2*dl2, 0.0))
    return theta - delta, theta + eps, phi

ROWS = [(36,12,2,0),(20,12,2,16),(18,12,2,18),(36,14,0,0),(35,14,0,1),(18,14,0,18),
        (2,97,1,0),(1,97,1,1),(0,29,1,0),(2,98,0,0),(1,98,0,1),(0,30,0,0),
        (54,0,0,0),(53,0,0,1),(30,0,0,24),(29,0,0,25),(28,0,0,26),(27,0,0,27)]

if __name__ == "__main__":
    print("e,f,g,h,m8_L,m8_U,m8_phi,m10_L,m10_U,m10_phi")
    for r in ROWS:
        a = interval(*r, method=8); b = interval(*r, method=10)
        print(",".join(map(str, r)) + "," + ",".join(f"{v:.6f}" for v in a + b))
```

### 3.2 Values (95%, z = 1.959964; printed from b11, pp. 2641-2642)

| e, f, g, h | printed m8 (L, U) | research m8 L, U (phi) | printed m10 (L, U) | research m10 L, U (phi) |
|---|---|---|---|---|
| 36, 12, 2, 0 | 0.0569, 0.3404 | 0.056930, 0.340428 (-0.114708) | 0.0569, 0.3404 | 0.056930, 0.340428 (-0.114708) |
| 20, 12, 2, 16 | 0.0618, 0.3242 | 0.061805, 0.324162 (0.496924) | 0.0562, 0.3292 | 0.056156, 0.329207 (0.454954) |
| 18, 12, 2, 18 | 0.0618, 0.3239 | 0.061814, 0.323916 (0.500000) | 0.0562, 0.3290 | 0.056172, 0.328976 (0.458333) |
| 36, 14, 0, 0 | 0.1528, 0.4167 | 0.152840, 0.416651 (0.000000) | 0.1528, 0.4167 | 0.152840, 0.416651 (0.000000) |
| 35, 14, 0, 1 | 0.1573, 0.4149 | 0.157320, 0.414872 (0.218218) | 0.1461, 0.4175 | 0.146074, 0.417462 (0.062348) |
| 18, 14, 0, 18 | 0.1504, 0.3910 | 0.150361, 0.390952 (0.562500) | 0.1441, 0.3963 | 0.144083, 0.396325 (0.519097) |
| 2, 97, 1, 0 | 0.8721, 0.9854 | 0.872116, 0.985366 (-0.571489) | 0.8721, 0.9854 | 0.872116, 0.985366 (-0.571489) |
| 1, 97, 1, 1 | 0.8737, 0.9850 | 0.873672, 0.985026 (-0.489796) | 0.8736, 0.9850 | 0.873672, 0.985026 (-0.489796) |
| 0, 29, 1, 0 | 0.6666, 0.9882 | 0.666592, 0.988183 (-1.000000) | 0.6666, 0.9882 | 0.666592, 0.988183 (-1.000000) |
| 2, 98, 0, 0 | 0.9178, 0.9945 | 0.917793, 0.994498 (0.000000) | 0.9178, 0.9945 | 0.917793, 0.994498 (0.000000) |
| 1, 98, 0, 1 | 0.9174, 0.9916 | 0.917406, 0.991584 (0.010101) | 0.9171, 0.9916 | 0.917087, 0.991643 (0.000000) |
| 0, 30, 0, 0 | 0.8395, 1.0 | 0.839468, 1.000000 (0.000000) | 0.8395, 1.0 | 0.839468, 1.000000 (0.000000) |
| 54, 0, 0, 0 | -0.0664, 0.0664 | -0.066414, 0.066414 (0.000000) | -0.0664, 0.0664 | -0.066414, 0.066414 (0.000000) |
| 53, 0, 0, 1 | -0.0640, 0.0640 | -0.063954, 0.063954 (1.000000) | -0.0729, 0.0729 | -0.072938, 0.072938 (0.490566) |
| 30, 0, 0, 24 | -0.0074, 0.0074 | -0.007379, 0.007379 (1.000000) | -0.0358, 0.0358 | -0.035838, 0.035838 (0.962500) |
| 29, 0, 0, 25 | -0.0049, 0.0049 | -0.004920, 0.004920 (1.000000) | -0.0354, 0.0354 | -0.035413, 0.035413 (0.962759) |
| 28, 0, 0, 26 | -0.0025, 0.0025 | -0.002460, 0.002460 (1.000000) | -0.0352, 0.0352 | -0.035156, 0.035156 (0.962912) |
| 27, 0, 0, 27 | 0.0, 0.0 | 0.000000, 0.000000 (1.000000) | -0.0351, 0.0351 | -0.035070, 0.035070 (0.962963) |

### 3.3 Second research implementation

`newcombe()` in `docs/lab/research-review-audit/agents-1210b/b98/stats_r8.py:24-42` (committed 748f80a4b; file sha256
f477e20c5e1d3251cde8fdd019403c2dfd33a230169b5dad5c6827bb241b2409), also written from p. 2639 without repository
imports. Its two functions (lines 9-43) were copied to a scratch file and evaluated on the 18 rows: it agrees with
§3.1 within 0.000001 on **36/36** row-method pairs (largest difference 1.1e-16). Its own `goldens()` tolerance (6e-5)
is looser than the rule below; this record uses the rule below.

## 4. Tolerance and slip row (fixed before any MG-1129 value was read)

- Against printed Table III: |computed - printed| <= 0.00005 per limit (half a unit in the fourth decimal; printed 1.0
  and 0.0 read as 1.0000 and 0.0000).
- Between implementations: <= 0.000001, or half a unit of MG-1129's last decimal if its goldens carry fewer than six.
- Slip row: (1, 97, 1, 1), method 10 lower limit. eh = 1 < fg = 97, so method 10 equals method 8 by definition; the
  computed value 0.873672 is printed 0.8737 for method 8 and 0.8736 for method 10 (difference 0.000072). It is
  reported, never used as a golden, and the row is judged against the research value.
- Result now: method 8 **18/18** rows and method 10 **17/18** rows within 0.00005 (largest difference 0.000049 for
  both methods); the one miss is the slip row.
- Rows where methods 8 and 10 differ (the informative goldens): (20, 12, 2, 16), (18, 12, 2, 18), (35, 14, 0, 1),
  (18, 14, 0, 18), (1, 98, 0, 1) floored to phi 0, (53, 0, 0, 1), (30, 0, 0, 24), (29, 0, 0, 25), (28, 0, 0, 26),
  (27, 0, 0, 27) (method 8 zero-width).

## 5. Comparison with MG-1129 (empty until MG-1129 is recorded pass after T6)

MG-1129 commit: ____ (must be later than this file's commit). Golden file: ____. CTest log: ____. z used: ____.
Precision (decimals): ____.

| e, f, g, h | method | MG-1129 L, U | diff to printed (max) | diff to research (max) | verdict |
|---|---|---|---|---|---|
| 36, 12, 2, 0 | 8 | ____ | ____ | ____ | ____ |
| 36, 12, 2, 0 | 10 | ____ | ____ | ____ | ____ |
| 20, 12, 2, 16 | 8 | ____ | ____ | ____ | ____ |
| 20, 12, 2, 16 | 10 | ____ | ____ | ____ | ____ |
| 18, 12, 2, 18 | 8 | ____ | ____ | ____ | ____ |
| 18, 12, 2, 18 | 10 | ____ | ____ | ____ | ____ |
| 36, 14, 0, 0 | 8 | ____ | ____ | ____ | ____ |
| 36, 14, 0, 0 | 10 | ____ | ____ | ____ | ____ |
| 35, 14, 0, 1 | 8 | ____ | ____ | ____ | ____ |
| 35, 14, 0, 1 | 10 | ____ | ____ | ____ | ____ |
| 18, 14, 0, 18 | 8 | ____ | ____ | ____ | ____ |
| 18, 14, 0, 18 | 10 | ____ | ____ | ____ | ____ |
| 2, 97, 1, 0 | 8 | ____ | ____ | ____ | ____ |
| 2, 97, 1, 0 | 10 | ____ | ____ | ____ | ____ |
| 1, 97, 1, 1 | 8 | ____ | ____ | ____ | ____ |
| 1, 97, 1, 1 | 10 | ____ | ____ | ____ | ____ |
| 0, 29, 1, 0 | 8 | ____ | ____ | ____ | ____ |
| 0, 29, 1, 0 | 10 | ____ | ____ | ____ | ____ |
| 2, 98, 0, 0 | 8 | ____ | ____ | ____ | ____ |
| 2, 98, 0, 0 | 10 | ____ | ____ | ____ | ____ |
| 1, 98, 0, 1 | 8 | ____ | ____ | ____ | ____ |
| 1, 98, 0, 1 | 10 | ____ | ____ | ____ | ____ |
| 0, 30, 0, 0 | 8 | ____ | ____ | ____ | ____ |
| 0, 30, 0, 0 | 10 | ____ | ____ | ____ | ____ |
| 54, 0, 0, 0 | 8 | ____ | ____ | ____ | ____ |
| 54, 0, 0, 0 | 10 | ____ | ____ | ____ | ____ |
| 53, 0, 0, 1 | 8 | ____ | ____ | ____ | ____ |
| 53, 0, 0, 1 | 10 | ____ | ____ | ____ | ____ |
| 30, 0, 0, 24 | 8 | ____ | ____ | ____ | ____ |
| 30, 0, 0, 24 | 10 | ____ | ____ | ____ | ____ |
| 29, 0, 0, 25 | 8 | ____ | ____ | ____ | ____ |
| 29, 0, 0, 25 | 10 | ____ | ____ | ____ | ____ |
| 28, 0, 0, 26 | 8 | ____ | ____ | ____ | ____ |
| 28, 0, 0, 26 | 10 | ____ | ____ | ____ | ____ |
| 27, 0, 0, 27 | 8 | ____ | ____ | ____ | ____ |
| 27, 0, 0, 27 | 10 | ____ | ____ | ____ | ____ |

Rows judged: ____ / 36. PASS ____, FAIL ____, missing ____. Each FAIL or missing row goes to engineering through
`specs/rp-208-method-10-independent-check/handoff.md`; research values are never changed to match.

## 6. RC1 text still says method 8

### 6.1 Receipt taken 2026-12-10 (research/paper working tree)

Command: `grep -n -i "method 8\|method 10\|method-8\|method-10" docs/lab/paper/manuscript.md docs/lab/paper/technical-report.md`.
Classes: RC1 interval, post-RC1 line, definition, history (paper v1).

| file:line | words (short) | class | verdict |
|---|---|---|---|
| manuscript.md:1066-1069 | "Paired intervals printed by the RC1 code are Newcombe's method 8" | RC1 interval | method 8: ok |
| manuscript.md:1076 | T1 interval "re-reported under its true label, method 8" | post-RC1 line | method 8 with method-10 recomputation beside: ok |
| manuscript.md:1459-1463 | limitation 14, mislabel; later lines report "method 8 under that name" | definition | ok |
| manuscript.md:1700 | half-width "tracks the Newcombe method 10" | post-RC1 line (400 USD design sizing) | not an RC1 interval: ok |
| technical-report.md:689, 735, 867, 902 | X2 post hoc "method 10, computed by posthoc_genre.py" | history (paper v1 X2) | true method 10: `exp/posthoc_genre.py:34` uses the corrected numerator: ok |
| technical-report.md:1490-1493 | RC1 intervals "written as method 8" | RC1 interval | method 8: ok |

RC1 paired intervals labelled method 10: **0** (acceptance 0).

### 6.2 Receipt at comparison time

Taken: ____ (EST), commit ____. RC1 intervals labelled method 10: ____ (acceptance 0).

## 7. Verdict

- Reference (US1): **done**. 18/18 m8, 17/18 m10 (slip row named); two research implementations agree 36/36.
- MG-1129 comparison (US2): **waiting** (MG-1129 after T6).
- RC1 label (US3): **0 now**; retaken at comparison time.
- Acceptance ("All Table III rows reproduced within stated rounding by research code independent of MG-1129; RC1 text
  still says method 8"): research side met now; the feature closes when §5 and §6.2 are filled.
