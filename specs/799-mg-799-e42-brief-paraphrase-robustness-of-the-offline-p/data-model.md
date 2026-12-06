# Data model: E42

- Paraphrase doc (MG-713): brief_id, original, paraphrases[{id, text, templates[{id, class}], targets}].
- Pair row: id, brief, arm, label, is_model_result, provider_is_mock (mock only), classes, parse_failure, agree,
  fields {field: {original, paraphrase, target, stated, verdict, target_check}} (MG-716 block) or null.
- Agreement table: primary, fields {tempo, metre, key, length_bars, section_count, genre, section_names}, classes
  {class}, silent_defaults {field}, parse_failures: each {rate, interval, pairs, briefs}.
