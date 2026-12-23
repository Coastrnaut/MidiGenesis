# Research: MG-1877

- Set-versus-set comparisons in the product: `studio stats association` auc (Mann-Whitney AUC) and cliff (Cliff's
  delta) over `high` and `low`. The per-song form (`known_groups`) and the correlations already carry their own sizes.
  The comparative benchmark's comparisons are paired and already state `pairs` and `excluded_pairs`.
- Decision: count after `numbersOf` (non-numeric entries dropped), because that is what the estimate used.
- Decision: leave the catalog schema unchanged; its description already says keys outside the subset exist
  (`estimate` is one). Changing it would move the interface index and the recorded help captures for no reader gain.
- AC-2: met by MG-1255/MG-3103 (benchmark `turns[]` with full `diagnostics`) and the MG-739/MG-913 taxonomy turn rule;
  the reader link (taxonomy over benchmark turns) is a proposed split.
