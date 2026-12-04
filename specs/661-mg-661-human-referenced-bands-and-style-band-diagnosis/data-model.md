# Data model (MG-661)

## ReferenceSource (frozen file `sources[]`)
source_key (`<claim reason>:<work_key>`, unique), claim_reason, work_key, title, year, locator, quote (lit finding
verbatim), lit_record, cache_sha256, status (`band` | `literature-only, not transcribed`).

## MeasureMapping (`mapping[]`)
source_key (listed), measure (source's own name), metric_id (registry id or null), definition_match (bool), reason.
Key: (source_key, measure, metric_id).

## StyleBand (`bands[]`)
style, metric_id, low, high (normalized 0..1, low <= high), source_key, measure, quoted_low, quoted_high (strings as in
quote), scale (1 or 100), locator, quote. Unique per (style, metric_id).
Validation order: source listed -> mapping row -> definition_match -> citation complete -> range valid -> unique.

## StyleBandRefusal
band (as given), code (`style_band.source_not_listed` | `.unmapped_measure` | `.measure_mismatch` |
`.missing_citation` | `.bad_range` | `.duplicate`), message.

## StyleBandSet
sourceKeys, mapping, bands (accepted), refusals.

## StyleBandDiagnosis
style, entries[] (metric_id, value or null, low, high, status below|within|above|unknown, deviation, penalty,
source_key, measure, locator), labels[2], note.

## GenreTarget (extended)
+ soft (bool); ids gain `band:<metric id>`.
