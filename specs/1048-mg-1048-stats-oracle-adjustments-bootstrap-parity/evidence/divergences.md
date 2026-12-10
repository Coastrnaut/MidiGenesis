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
