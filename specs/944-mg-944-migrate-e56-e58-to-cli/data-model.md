# Data model: E56 and E58 migration (MG-944)

| Entity | Fields | Rules |
|---|---|---|
| Cell record (corpus read) | id, arm, provider, label, prompt, seed, plan_file, plan_sha256_ok, grade, status, reason, requests, repairs, midi_sha256, shares_plan_with | LLM_ARMS = claude-direct-mgl, claude-tools, local-llm, local-llm-tools |
| E56 cell row | id, arm, provider, label, prompt, seed, status (not_accepted, excluded, refused, accepted, failed), verdicts, declared, itt (0.0 default, null when excluded), pp, realised_key | mismatch -> excluded; bindable -> realised and scored |
| E56 A4 row | id, prompt, seed, initial, final, improvement, accepted | only with a shared accepted claude-direct-mgl plan |
| E56 arm | provider, cells, accepted, accepted_rate (6 places), itt, per_protocol, attributes{f: met, stated} | prompt means then mean, 6 places |
| E56 pairing | prompts, mean_difference, hodges_lehmann{estimate, interval, method, resamples, seed, zeros} | common prompts only; never pooled across providers |
| E56 X8 row | statement, x8, observed, agrees | X8_SEED 2026; accepted counts include refused |
| E58 drift row | id, arm, provider, label, recorded_sha256, realised_sha256, causes, unexplained, first_difference | causes a CADENCE, b ENERGY or DENSITY |
| E58 funnel | per arm: provider, cells, requests, repairs, status{}, accepted, repairs_per_cell | every cell |
| E58 variance split | total, prompt_share, plan_residual_share, seed_share, plans, prompts, llm_sample | per provider and metric; not_estimable below two plans |
| Plan-stage file | ordered cells to realise, seeds, plan paths, E56 brief_text per prompt, A4 cells | written in the run folder |
