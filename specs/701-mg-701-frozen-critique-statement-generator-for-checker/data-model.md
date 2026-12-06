# Data model: MG-701

## facts.json (`midigenesis.r6.critique_facts.v1`)
- `capture`: command template, binary `--version --json` object, fixture set sha256, date.
- `songs[]`: `song` (main-NN), `fixture_sha256`, `sections[]` {`id` F-NN-S-NAME, `name`, `start_bar`, `end_bar`},
  `facts[]` {`id`, `kind` metric|located|direction, `metric`, `value` (number, metric and located),
  `section` (located), `direction` above|below and `median` (direction), `units`, `explanation`}.

## critique_templates.json (`midigenesis.r6.critique_templates.v1`)
- `checker_paths[]`, `aliases{metric id: plain name}`, `invented_metrics[]`, `sections_ordinal` rules,
  `templates[]` {`id`, `class`, `forms[]` (family tags), `pattern` with {metric} {value} {loc} {song} {hedge} slots,
  `number` format (dec2|dec3|pct0|pct1|none)}.

## statements.jsonl (`midigenesis.r6.critique_statement.v1`, one per line, sorted keys)
- `id` S-0001..S-0600, `song`, `text`, `class`, `label` supported|contradicted|unsupported|not_checkable,
  `forms[]`, `template`, `source_fact`, `stated` {`number`, `precision`} or null, `stated_section` or null,
  `stated_direction` or null.

## manifest.json (`midigenesis.r6.critique_validation_manifest.v1`)
- `files[]` {`path`, `sha256`, `size`} for facts.json, critique_templates.json, statements.jsonl, README.md;
  `counts` by label and class; `set_sha256` (sha256 over the sorted `path sha256` lines); `frozen_before` "R6-158".

## Validation rules
- 600 records; counts per class as in plan; label = LABEL[class]; source_fact exists; precision rule holds for
  true_precision and fails for altered_number; wrong_bar section differs from the fact's section; wrong_direction
  direction differs; invented metric not an id or alias; texts unique.
