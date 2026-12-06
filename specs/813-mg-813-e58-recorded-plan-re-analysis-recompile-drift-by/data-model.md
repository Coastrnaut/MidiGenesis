# Data model: E58

- Accepted plan (loader record): id, arm, provider, prompt, seed, label, plan_file, midi_sha256, grade, reason.
- Drift row: id, arm, provider, label, recorded_sha256, realised_sha256, causes (subset of a, b), unexplained,
  first_difference.
- Construct table: arm -> {provider, plans, keywords {keyword: plans using}, never_used}.
- Funnel row: arm -> {provider, cells, requests, repairs, repairs_per_cell, status {status: count}, accepted}.
- Variance row: provider -> metric -> {total, prompt_share, plan_residual_share, seed_share, plans, prompts,
  llm_sample "not_estimable"} or {status not_estimable, reason}.
