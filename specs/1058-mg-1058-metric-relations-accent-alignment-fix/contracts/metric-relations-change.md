# Contract: MG-1058 change
- The `velocity_scale` cell (MG-287 velocity x0.82, last column of `MG_R`) of the `rhythm.accent_alignment` row in
  `src/analysis/metric_relations_data.cpp`, as read through the relation catalogue of
  `include/midigenesis/analysis/metamorphic_relations.h` (`RelationInfo`/`ExpectationSet`), is kind known-change with
  direction "does not move away from 0.5" (reason key `mg287_vel_acc_toward_half`); no new public function.
- `metricCard("rhythm.accent_alignment").failureModes` names: velocity gap > 17.8 changes the value under scaling;
  clamp at |d| >= 32; drums included; 6/8 eighth grid gives 0.5.
- `weightProfileFor("progressive_trance").targets` is empty; weights unchanged.
- Declaration check output adds `relation_table_sha256 old=<hex> new=<hex>`.
