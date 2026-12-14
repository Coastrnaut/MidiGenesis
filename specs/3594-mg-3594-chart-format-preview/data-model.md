# Data model: MG Chart format preview

## FormatChange
| Field | Meaning |
|---|---|
| `line` | line from 1 |
| `col`, `end_col` | byte columns from 1, end exclusive (MG-3570 spans) |
| `kind` | `normalisation` \| `variant` \| `kept` \| `proposal` |
| `rule` | `funk.n_bracket_chord/1`, `funk.m_mark_after_length/1`, `funk.drum_o/1`, `text.trailing_space/1`, `text.inner_space/1` |
| `old`, `new` | exact bytes; `new` empty for `kept` |
| `reason` | proposals only: `mark_ignored_by_builder` \| `expansion_changed` |
| `effect` | proposals only: one plain sentence (for example "adds a fall on the chord at bar 3") |

Rules: spans on one line are disjoint and listed in column order; changes are sorted by line then column.

## FormatPreview
| Field | Meaning |
|---|---|
| `schema` | `mg.chart.format/1` |
| `rules` | `mgchart-format/1` |
| `dialect` | `industrial` \| `funk` |
| `verdict` | `identical` \| `refused` |
| `source_sha256`, `formatted_sha256` | SHA-256 of the input bytes and of the formatted text (equal when no change applies) |
| `changes` | list of FormatChange |
| `diff` | unified diff source -> formatted (empty when equal) |
| `diagnostics` | F1 diagnostics of the source, as F1 defines them |
| `refusals` | codes when `refused`: F1 blocking codes, `chart.format.nothing`, `chart.format.encoding` |

State: none; the preview is a pure function of (text, dialect, rules version).
