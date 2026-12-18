# Contract: per-metric explanations (MG-3623)

## C1 `midigenesis suggest ... --json` (additive fields)
| Field | Type | Meaning |
|---|---|---|
| `midi.melody.weighted_terms_track` | string | track read by the weighted `melody.*` terms (the pinned lead) |
| `midi.melody.melody_source` | `lead`\|`theme`\|`fallback`\|`none` | whole-song melody source used by other melody-line metrics |
| `midi.melody.melody_source_tracks` | string[] | tracks of that source |
| `midi.melody.note` | string | why that source was chosen |
| `midi.unknown` | {metric: string} | reason, starting `unknown: `, per unknown MIDI term |
| `midi.explanations` | {metric: string} | measured counts per known MIDI term |
| `chart.unknown` | {metric: string} | chart terms without a numeric value |

Existing fields are unchanged.

## C2 `review_evidence.term_explanations(before, after, before_raw=None, after_raw=None, floor=1e-9, keymap=None, original_raw=None, silent_report_only=False, proven=())`
Returns `mg.term.explanation/1` (see data-model.md). Never raises for lost or gained terms; it records refusals. The optional `keymap` arguments add the `silent`/`silent_new` section and the `silent_new`/`needs_probe` refusals; that rule is owned by decision 140 and MG-3627, not by this feature.

## C3 `review_summary.explanation_lines(explanation) -> list[str]`
Lines: melody sources; per side `CHART +x.xxxxxxxxx points (tie)`; per moved or unknown term `metric +points [unknown: reason]`;
`REFUSED: ...`; `velocity span a -> b (+n units, p chart points each)`; `timing: m onsets moved, k by one tick, q chart points from timing terms`.

## C4 Test
CTest `cli.term_explanation` (labels: Release product suite).
