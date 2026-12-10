# Contract: MG-1058 change
- `relationDeclaration("rhythm.accent_alignment", "mg287_velocity")` → kind known-change, map "does not move away from 0.5".
- `metricCard("rhythm.accent_alignment").failureModes` names: velocity gap > 17.8 changes the value under scaling;
  clamp at |d| >= 32; drums included; 6/8 eighth grid gives 0.5.
- `weightProfileFor("progressive_trance").targets` is empty; weights unchanged.
- Declaration check output adds `relation_table_sha256 old=<hex> new=<hex>`.
