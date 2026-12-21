# Research: MG-1919

- **D1 Ranking source**: reuse `xstats::signedRanks(diffs, zm)` and `xstats::rankBiserial` (the C++ port of stats.py
  `_signed_ranks`/`rank_biserial`, mid-ranks for ties). Rationale: already parity-checked against stats.py.
  Alternative: a second ranking in the CLI (rejected: duplicate code).
- **D2 Zero handling**: `zm == "pratt"` -> `signedRanks(d, "pratt")`, key `rank_biserial_pratt`; anything else
  (wilcox, drop, permutation) -> `signedRanks(d, "wilcox")`, key `rank_biserial`. Null when W+ + W- = 0 (stats.py returns
  0 there; the AC asks for null). Alternative: always both keys (rejected: AC names one key per method).
- **D3 Minimum n**: none typed (spec Clarifications); MG-1876 owns recorded minimums.
- **D4 Independent oracle**: new method `rank_biserial` in mg_oracle_stats_methods, computed from the oracle's own
  doubled ranks (`doubledRanks`), args `diffs`, `zero_method`; output `rank_biserial` (number, or null with reason
  "no non-zero differences"). Parity rows map product path `rank_biserial` or `rank_biserial_pratt` to it, tol
  rel:1e-12. Planted value on one row proves detection. Rationale: the oracle's PROTOCOL lists rankBiserial as a
  follow-up "not in the oracle"; this closes it for the paired command.
- **D5 Captures**: `cli.r7_stats_paired` compares whole results with committed captures; they are re-recorded with
  `-DWRITE=ON` and the diff is checked to add only the new key. No runtime-pin set holds a paired capture.
