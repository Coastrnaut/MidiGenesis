# Data model: definitions version 2 checkers

- **VoiceCheckOptions**: `definitionsVersion` (1|2, default 1), `inputKind` (score|performed, default score),
  `preprocessing` (none|"pre/1"). Rule: performed and no preprocessing -> validation error naming `preprocessing`.
- **CadenceOptions**: `definitionsVersion` (1|2, default 1).
- **Finding** (`mg.theory.finding/1`): adds evidence `persistence_ticks` (V6), `separation: "sep/1"` (V7); rule id
  `vl.dim_to_perfect_fifth` (V11, severity warning, location t2, voices upper/lower, evidence pitches and intervals).
- **VoiceCheckReport**: adds `melody_pair` (info findings, V7), `preprocessing` and `diagnostics` (V13).
