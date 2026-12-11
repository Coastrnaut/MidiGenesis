# Research: MG-1047 independent statistics oracle, part a

Rules in force: R1-R7 of `docs/lab/round8/oracle-independence.md` (research's final criteria note is owed; this
feature records its reversible defaults for the R7 review). Inputs: F33 planning note (round8/plan-g3-f19), master
plan R8F33 and the F33 acceptance references, MG-1037's oracle contract pattern.

## R1 Separate program, not an extension of mg_oracle_stats

- Decision: new target `mg_oracle_stats_methods` in `tests/oracles/stats_methods/`.
- Rationale: MG-863's `mg_oracle_stats` re-implements the MG-285/287 Python oracles; its signed-rank and Holm code
  belong to that older scope and authorship. A separate folder keeps the R2 "separate method" and R7 review clean and
  lets the strict guard rules apply only to the new folder.
- Alternatives: extend `mg_oracle_stats` (rejected: mixes authorship, and the strict rules would re-judge old code).

## R2 Algorithms (R2 "separate method" case per method)

| Method | Oracle algorithm | Source cited in the file | R2 case |
|---|---|---|---|
| Wilcoxon signed-rank exact | m <= 25: mid-ranks doubled to integers; full enumeration of all 2^m sign vectors (Gray-code incremental sum) counting W+ <= w and >= w; p = count / 2^m. 26 <= m <= 500 (research protocol review S2): generating-function product over doubled ranks, coefficient vector of length sum(2r)+1 in double, each factor (1 + x^(2r)) / 2 applied by one shifted add; both: two-sided = 2 x smaller tail capped at 1 (HWC 2014 §3.1, S6) | Wilcoxon 1945; Pratt 1959 (zero rule); Hollander, Wolfe and Chicken 2014 §3.1 | separate method (product uses a recursion over rank sums, per its header comment); the two oracle methods cross-check each other for m <= 25 |
| sign test | zeros dropped; binomial(n, 1/2) tails by integer binomial coefficients (exact, n <= 60 in 64-bit) | Hollander, Wolfe and Chicken 2014 §3.4 | only one practical method: written from the source |
| Hodges-Lehmann one-sample | list all n(n+1)/2 Walsh averages, sort, take the median | Hodges and Lehmann 1963; HWC 2014 §3.2 | separate method (sorted Walsh list) |
| Wilson | closed form with z = 1.959963984540054 | Wilson 1927; z = Phi^-1(0.975) to double precision | one method, from the source |
| Clopper-Pearson | bisection on exact binomial tails (pmf by multiplicative recurrence in long double) until the bracket is <= 1e-15 relative; closed forms at k = 0 and k = n | Clopper and Pearson 1934 | separate method from a beta-quantile route |
| rule of three | 3 / n | Hanley and Lippman-Hand 1983 | one method |
| exact binomial | pmf by recurrence; one-sided tails; two-sided by small p-values with factor 1 + 1e-7 | R `binom.test` documentation (method of small p-values) | one method |
| exact McNemar | exact binomial on b of b + c at 1/2; b + c = 0 gives p = 1 | McNemar 1947; Agresti 2013 §11.1 | one method |
| Hodges-Lehmann interval (research objection 2026-12-09 via PM) | sorted Walsh list; C = floor(n(n+1)/4 - z sqrt(n(n+1)(2n+1)/24) + 0.5), zeros kept, no tie correction; bounds W_(C), W_(M+1-C); C < 1 gives null bounds | Hollander, Wolfe and Chicken 2014 §3.2 (large-sample approximation); Hodges and Lehmann 1963 | separate method (normal-approximation inversion, written from the book) |
| paired Newcombe (research objection 2026-12-09 via PM) | Wilson limits of both marginals, correlation phi of the 2x2 table (0 when a marginal product is 0), Newcombe's delta and epsilon square-root combination, no continuity correction | Newcombe 1998, Statistics in Medicine 17:2635-2650, method 10 | one method, from the paper |
| Fisher exact | hypergeometric pmf over the support by recurrence; one-sided tails; two-sided by small p-values with factor 1 + 1e-7 | Fisher 1935; Agresti 2013 §3.5; R `fisher.test` documentation | one method |

## R3 Exactness and number output

- Decision: enumeration p values are exact rationals (count / 2^m); binomial and hypergeometric sums use integer
  coefficients when they fit in 64 bits and long double otherwise; results are printed with `std::to_chars`
  shortest round-trip form so equal doubles print equally.
- Rationale: makes "exact" comparisons meaningful across runtimes (C42: exact discrete and decisions).

## R4 Tolerances (declared before the first run, R6)

- Exact fields (counts, W+, decisions, enumeration p, McNemar/binomial p where the golden is a rational): exact
  double equality.
- Continuous fields from closed forms or bisection (Wilson, Clopper-Pearson interior bounds, paired Newcombe diff,
  bounds and phi): relative 1e-12. Hodges-Lehmann interval bounds and C are exact (order statistics of Walsh halves).
- Golden values taken from a published table with limited digits: absolute half a unit of the last published digit
  (stated per field as `published:<digits>`), never tighter or looser than the table.
- Spec FR-010 states these three classes.

## R5 Goldens (R3 anchor both)

- Decision: each golden case carries `working` (hand arithmetic, e.g. "ranks of |d| = 1,2.5,2.5,4; W+ = 1+2.5+4 =
  7.5; 2 of 16 sign vectors give W+ >= 7.5") or `citation` (table and page). Written before the code; pinned by
  `contract/manifest.sha256` checked with CMake `file(SHA256)`.
- The MG-721 reference files are not used as goldens here (they are MG-1048's parity input); the goldens are new
  hand cases so they are independent of `stats_reference.py`.

## R6 Planted defects

- Tie defect: `--plant ties-ordinal` ranks tied absolute values by order of appearance instead of mid-ranks; at least
  two goldens have ties whose W+ or p changes under ordinal ranks (shown in their `working`).
- Planted wrong expectations: one per method group at least (paired p, HL estimate, Wilson low, Clopper-Pearson high,
  binomial two-sided, McNemar, Fisher two-sided), each one field changed, each must be reported as a mismatch of
  that field.

## R7 Refusals

- Exit 5 with `oracle stats methods: <case>: <field>: <reason>` on standard error for: negative n or k, k > n,
  non-integer count, non-finite number, level outside (0, 1), more than 25 non-zero Wilcoxon differences, a negative
  or non-integer Fisher cell. n = 0 for Wilson and rule of three gives null bounds with `reason: "n is 0"` (exit 0).

## R8 Guard rule design (strict folders)

- Strict folder: a source folder whose path ends in `/tests/oracles/stats_methods` or `/tests/oracles/theory`, or
  lies under `/tests/oracles/planted/strict_`. Only strict folders get rules (a)-(c); every oracle keeps the three
  existing rules.
- (a) Forbidden header names: `portable_math.h`, `python_math.h`, `experiment_stats.h`, `paired_stats.h`,
  `py_random.h`, `py_sum.h` (the product statistics and Python-emulation headers seen while planning) included by
  any path. MG-1049 adds the theory names. Applies to every oracle (cheap and never legitimate).
- (b) Shared constants: decimal floating literals with 8 or more significant digits (regex over the text, comments
  stripped) in strict-folder sources, compared with the same literals in the product statistics files
  (`src/analysis/experiment_stats*.cpp`, `src/analysis/paired_stats.cpp`, `src/core/portable_math.cpp`,
  `include/midigenesis/core/portable_math.h`, `include/midigenesis/core/python_math.h`,
  `include/midigenesis/analysis/experiment_stats.h`, `include/midigenesis/analysis/paired_stats.h`); a match not on
  the folder's `constants.txt` allow-list is a defect. Literal normalisation: strip a trailing `f`/`L`, compare the
  digit string with leading zeros and the decimal point removed and trailing zeros trimmed.
- (c) Authorship record: strict folders must hold `PROTOCOL.md` with non-empty `Author:`, `Date:`, `Sources read:`
  and `Not read:` lines.
- Threshold 8 digits: below that, values like 0.05 or 1.96 are common and not "critical tables"; at 8+ a match is
  almost surely a copy. Reversible default for research review.
- Alternatives: token-shingle similarity scan (planning note §4.4.3) deferred: noisy and needs a threshold research
  has not ruled on; the header-name and constant rules cover AC01's stated negatives.

## R9 Product-to-oracle direction

- MG-1026's `governance.r8_oracle_contamination` checks product build files and sources for oracle use; this feature
  does not touch it or its exception list (FR-015).

## R10 Authorship and not-read list

- The author of this oracle (the G12 agent session) did not write the Round 7 product port (MG-898..905) or
  `stats.py`. While planning it saw only product header declarations (`experiment_stats.h` signatures and the
  argument-name mapping of `referenceCall`, `src/analysis/experiment_stats_validate.cpp:166-215`) and the MG-721 case
  files' argument names and one expected value (used for the two-sided convention). It will not open the bodies of
  `src/analysis/experiment_stats_*.cpp`, `paired_stats.cpp`, `portable_math.cpp`, `scripts/experiments/stats.py`,
  `tests/r6/stats/stats_reference.py` or MG-863's `tests/oracles/stats/stats.cpp`. Recorded in `PROTOCOL.md`.

## R11 Research protocol review 2026-12-09 via PM (S2-S9)

- S2 large n. Decision: polynomial method for 26..500 non-zero differences, enumeration up to 25 as cross-check
  (contract runs both on every golden with m <= 25; agreement relative 1e-12). Rationale: vector length at m = 500 is
  about 250,000 doubles and 500 passes (about 1.3e8 adds), well under the contract timeout; doubles keep p within
  relative 1e-10 (declared class). Alternatives: big-integer counts (exact, more code, no gain at the declared
  tolerance); normal approximation (rejected: not exact).
- S3 anchors. Decision: one cited published value per method group, only from a source actually read; otherwise
  `"published_anchor": "not reached"` and an open item for research. Candidate anchors: Fisher 1935 tea-tasting table
  (Fisher exact); a Wilcoxon critical-value table entry and a worked HL example from Hollander, Wolfe and Chicken
  2014; Newcombe 1998 worked examples (paired Newcombe, Wilson). Each is used only if read at implement time.
- S4 divergence: Divergence section in PROTOCOL.md (spec FR-019).
- S6/S7: two-sided convention cited to HWC 2014 §3.1; 1 + 1e-7 labelled "convention of R, secondary".
- S8 and interim item 4: PROTOCOL.md names `tests/oracles/metric_family/json.cpp` as shared oracle test code; the
  target is created by `mg_add_oracle_target` with no product compile definitions, forced includes or product
  include directories, and the oracle reads only files given on its command line (FR-020).
