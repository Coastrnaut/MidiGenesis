# Data model: E42 and E47 migration (MG-941)

Shared entities as in specs/930-mg-930-migrate-e02-to-cli/data-model.md.

## E42

- **Plan cell**: name (`probe`, `offline/<id>`, `mock/<id>`, `mock-replies/<id>`), status (observed, parse_failure,
  excluded), fields (tempo, metre, key, length_bars, section_count, section_names, genre) or null, announced fields.
- **Pair row**: id, brief, arm `offline`, label `offline`, is_model_result false, classes (sorted), templates (sorted),
  status (`observed`, `excluded`, `excluded: original`), parse_failure (null, `paraphrase`, `original`), fields (per
  field verdict, target_check, stated) or null, agree (only when observed).
- **Rate**: rate (6 places), interval (6 places), pairs, briefs; null rate when no non-empty cluster.
- **Mock row**: id, arm `mock`, label `mock`, is_model_result false, status, provider_is_mock.

## E47

- **Coverage row**: unit, status (`observed`, `excluded`, `refused <code>`), pairs, skipped, skip_reasons.
- **Song difference**: song, pairs, mentioned, recall, baseline, difference (songs with no scored primary pair are
  logged and left out).
- **Arm row**: recall, persistence, points_away ({k, n, rate, ci}), mean_baseline, label (`mock` for the mock arm).
- **Secondary id**: `E47.secondary.class.<class>`, test text, k, n, baseline, p_raw.
- **Raw row**: unit, status (`ok`, `technical_failure`), values.random_locator, seed.
