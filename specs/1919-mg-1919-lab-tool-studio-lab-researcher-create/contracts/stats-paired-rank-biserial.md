# Contract: `studio stats paired` rank-biserial key

- Input: unchanged (`diffs` or `clusters`, `test`, `zero_method`, ...).
- Output: `rank_biserial` = (W+ - W-)/(W+ + W-) over the non-zero differences, mid-ranks for ties, zeros dropped before
  ranking; or, with `zero_method` pratt, `rank_biserial_pratt` with zeros ranked then dropped. Exactly one key present;
  null when W+ + W- = 0. All other keys unchanged.
- Examples: [0.4, -0.1, 0.7, 0.2, 0.0, 0.5] -> rank_biserial 0.8666666666666667; with pratt -> rank_biserial_pratt 0.8;
  [1, 1, -1, 2] -> 0.6; [0, 0, 0] -> null.
- Oracle: `mg_oracle_stats_methods` method `rank_biserial` (args `diffs`, `zero_method`), output key `rank_biserial`.
