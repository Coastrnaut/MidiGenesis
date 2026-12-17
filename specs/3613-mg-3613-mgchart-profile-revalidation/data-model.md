# Data model: MG-3613 · F06 profile revalidation

## Profile run row (profiles.tsv, tab-separated, header first)
id, adapter, declared_fields, attack_motion (true|false), lane (lead|bass|chords|drums), outcome, changed_events,
changed_fields, events_changed_by_field (field=count list), violations (empty when none), output_sha256.

outcome ∈ {changed; no-op: no matching event or pulse; no-op: role or instrument mismatch (percussion editor on a
pitched lane, refused by the chart surface); no-op: role or instrument mismatch (pitched articulation on a percussion
lane, refused by the chart surface); refused: <code>}.

## Summary (F06-summary.md)
counts per outcome and kind, contract totals, not-exercised properties with reasons, MG-3605 comparison, no-change list.
