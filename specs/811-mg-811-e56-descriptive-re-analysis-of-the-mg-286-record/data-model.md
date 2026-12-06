# Data model: E56

- **Cell row** (cells.json): id, arm, provider, label, prompt, seed, status (accepted | failed | refused | excluded |
  not_accepted), verdicts {tempo, key, metre: met | not_met | not_stated}, declared {field: pass}, pass (0/1 or null
  when excluded), realised_key.
- **Arm** (arms.json `arms`): arm, provider, cells, accepted, accepted_rate, itt, per_protocol, attributes {field:
  {met, stated}}.
- **Pairing** (arms.json `pairings`): name, provider, prompts, itt {mean_difference, hodges_lehmann row}, per_protocol
  {same}.
- **A4** (arms.json `a4`): rows {id, prompt, seed, initial, final, improvement, accepted}, not_refinable [ids],
  shift row, note "plan-level A4 adherence equals claude-direct-mgl by construction".
- **Census** (arms.json `census`): arm -> {matching, differing, no_plan}.
- **X8 row** (x8.json): statement, x8, observed, agrees.
