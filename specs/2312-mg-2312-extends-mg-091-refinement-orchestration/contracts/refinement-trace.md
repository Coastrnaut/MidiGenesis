# Contract: refinement trace and rule contracts (MG-2312)

- `noteDelta(before, after)`: by stable note id; same id with different content (track, start, pitch, duration,
  velocity) is changed; per-track counts by the track of the note (new track for changed and added).
- Trace: one entry each time a generation replaces the best; first batch excluded; no random draws.
- Rules (`EvolutionConfig::rules`, empty by default): for each scored song: check all rules in order; on a failure run
  that rule's repair once (a repair that changes nothing is a failed repair) and check all rules again; still failing:
  score = lowest double, lineage gets `rejected by rule <id>`, lineage log gets
  `<candidate id> rejected: rule <id>: bar N, track T, note K: <what>`. Repaired songs get lineage `repaired by rule <id>`.
- Counters: verified (songs checked), repaired (passed after repair), rejected. `bestPassesRules` false when the final
  best was rejected.
- No rules: identical to MG-091.
