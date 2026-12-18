# Data model: MG-3684

## Lead-lane map file (resources/factory/industrial/lead-lanes.tsv)
- UTF-8, LF line ends, final LF; first line exactly `title<TAB>lane<TAB>source_sha256<TAB>reason`.
- One row per title 001..200, sorted by title, four tab-separated fields:
  - title: three digits, unique.
  - lane: an industrial lane code (letters, digits) or the word `unknown`.
  - source_sha256: 64 lower-case hex digits (sha256 of the title's O chart bytes).
  - reason: non-empty text without tabs.
- Refusals (code `lead_map.format`): header, field count, title form, duplicate, empty lane, hash form, empty reason.

## LeadEntry (core)
- title, lane (empty when unknown), sourceSha256, reason; known() = lane not empty.

## LeadMap (core)
- id (`factory.leadmap.industrial`), sha256 (of the bytes), entries.

## lead_map report section (mg.chart.analysis/1, only when a title is given)
- title (string), lane (string or null), state (`mapped` | `unknown` | `absent`), source_sha256 (string or null),
  map_sha256 (string), source_matches (bool; false when not mapped).
