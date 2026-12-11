# MG-1048 parity divergences (T013, FR-018)

First native parity run, 2026-12-10, slot build of round8/mg-1047-1050-oracles (Python leg on CPython 3.12.10, the
pinned version): 66 product calls, 116 rows, 267 values; 0 unclassified disagreements; 4 values in 2 classified
divergences, listed in `tests/oracles/stats_methods/parity/divergences.json` and reported KNOWN by the test until research
rules. Engineering proposes the class; research rules (PROTOCOL.md Divergence). No golden, oracle or tolerance was changed.

| id | case (row) | field | product | stats.py | oracle | proposed class |
|---|---|---|---|---|---|---|
| PD-01 | rule_of_three/zero_in_300, `wilson_ci` (k = 0, n = 300) | low | 8.673617379884035e-19 | 8.673617379884035e-19 | 0.0 | product defect: rounding residue of (centre - half width) at the k = 0 boundary; Wilson 1927 gives exactly 0; no decision changes |
| PD-02 | rule_of_three/no_units, `exact_binomial` (k = 0, n = 0) | p_two_sided, p_greater, p_less | null | null | 1.0 | spec ambiguity: neither MG-721 nor MG-1047 states the exact binomial p at n = 0 (undefined versus the empty-sum value 1) |

Not compared (reported by the driver, not divergences): `bca_ci` and the percentile and cluster bootstrap bounds (the
product exports no resample indices, research R10); `hodges_lehmann_ci` (no product counterpart). Product finding
carried from research (FR-015): the product's BCa falls back to the percentile interval only below 2 units, the oracle
below 20 non-zero differences.

Reported to the lead in the group report for research's ruling.

## Research ruling 2026-12-10 (rulings section 21, a5 draft) and resolution

| id | ruling | resolution (round8/r8-rulings-a5a7) |
|---|---|---|
| PD-01 | product defect (numerical, no decision effect): the Wilson low at k = 0 is exactly 0 | product `wilson`, `wilsonF` and `stats.py` `wilson` return 0 at k = 0; boundary fields compared `exact` |
| PD-01b | the k = n analogue (k = n = 10: 0.9999999999999999, passing rel:1e-12 only) | both return 1 at k = n; the `binomial/k10_n10_p0.5` and `wilson/k20_n20` high fields compared `exact` |
| PD-02 | spec ambiguity resolved for null with reason `no trials` | the oracle adopts the rule (golden `n_zero`); McNemar b + c = 0 stays p = 1, stated in PROTOCOL.md |

`parity/divergences.json` lists no open divergence; the three entries are kept under `resolved`. No tolerance was
widened. Research asked the lead to check RC1 outputs for raw Wilson bounds within 1e-15 of 0 or 1 (reported, not
altered); that check is the lead's, not this branch's.
