# Data model: MG-927

- **TemplateList** (input bytes): `labels` {class -> label} in file order; `counts` {true_precision_metric,
  true_precision_located, altered_number, wrong_bar, wrong_direction, invented_metric, taste_advice};
  `hedges` [string]; `aliases` {metric -> alias}; `invented_metrics` [string]; `templates`
  [{id, class, kind (metric|located|direction|invented|section), number (dec2|dec3|pct0|pct1|none), forms, pattern}].
- **Facts** (input bytes): `songs` [{song, sections [{id, name, label, start_bar, end_bar}], facts [{id, kind
  (metric|located|direction), metric, value, section?, direction?, median?}]}].
- **Statement** (output line): {class, forms (sorted), id S-NNNN, label, song, source_fact, stated null|{number,
  precision, text}, stated_direction, stated_metric, stated_section, template, text}; sorted keys.
- **Manifest** (output): {schema, feature MG-701, r6_id R6-211, frozen_before, files [{path, sha256, size}] for
  facts, templates, statements, README in that order, counts {by_label, by_class}, set_sha256 = sha256 of
  "path sha\n" lines}.
- **Check result**: {outcome matches|differs, problems [string], statements, counts, set_sha256, manifest_sha256}.
- Validation: plan counts must be met; 1,000 redraws per statement at most; empty pool is an error.
