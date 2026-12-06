# Data model: MG-730

## Metric card (registry, MG-646; unchanged)
construct (string), status (checked | literature-only | unchecked), reference (string), failure modes (string),
interpretation (always "diagnostic, not quality"), relations (MG-712, nine declarations).

## Card text (derived)
`Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <failure modes>.`
Fields verbatim, no clipping, no trimming. Single source: `metricCardText`.

## Card object (JSON, derived)
`{construct, evidence_status, reference, known_failure_modes, interpretation, text}`; all strings; the first five equal
the registry export's card; `text` equals the card text.

## Card document `midigenesis.r6.metric_card.v1` (studio output `result`)
`{schema, id, family, kind, card, relations}`; relations = `[{relation, kind, map, tolerance, reason}]` (nine).

## Seed-variance metric row (mg.analyze_seeds.v1, additive)
adds `evidence_status` (string, registry status of the row's id).

## MCP metrics.catalog item (additive, required)
adds `card` (card object).
