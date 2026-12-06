# Contract: album checks (MG-695, R6-056)

Library (mg_core, Qt-free): `album.h` (order profiles, `Album::orderProfile`), `album_metrics.h` (checks, baseline,
screen). Diagnostics: `ws.album.order_profile` (unknown profile in `order_profile` or the `orderProfile`
argument; an unknown `arc_template` keeps the existing `ws.album.field`), `ws.album.dup_threshold` (threshold outside (0, 1]). No CLI command here (MG-702 adds
`studio album arc --order-profile`).

## Order profiles (lower score is better)
| Name | Rule |
|---|---|
| classic-v1 | number of failures of the MG-629 order rules: opener_strongest, energy_alternates (per step), tempo_peak_interior, closer_calmer, closer_not_weakest, neighbours_distinct (per pair) |
| rise-v1 | steps where energy falls by more than the margin |
| arch-v1 | with p the first highest-energy position: falls (> margin) before p, rises (> margin) after p, plus 1 if p is first or last in an album of 3 or more tracks |

## Arc baseline JSON
`{"distribution":{"<score>":count},"best_score","method":"exhaustive|sampled","observed_score","orders","outcome":"scored|no_profile","percentile","profile","rule","seed","statement","worst_score"}`;
with no profile: `{"outcome":"no_profile","statement":"no profile chosen","orders":0}`.

## Album checks JSON
`{"palette":{"outcome","programs":[...],"tracks":[{"track","outcome"}],"violations":[{"track","part","program"}]},"signature":{"outcome","signature","tracks":[{"track","outcome","bar"}]}}`.

## Duplication screen JSON
`{"outcome":"clear|flagged|not_applicable","representation":"interval","n":6,"version":"mg-743/1","threshold":{"value","status":"provisional|caller_set","note"},"pairs":[{"a","b","resemblance","containment_a_in_b","containment_b_in_a","flagged"}],"not_measured":[...]}`.
