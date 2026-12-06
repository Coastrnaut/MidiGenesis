# Contract: metric validity card surfaces (MG-730)

## Studio: `studio metrics card <id>|--all [--json]`
- Family mg.studio.cli/1; needs no song; read only; exit codes 0, 1, 2, 5.
- Params: `args` = [id] (positional) or `id` (request form); one id.
- Result (exit 0): `{"schema":"midigenesis.r6.metric_card.v1","id":..,"family":..,"kind":..,"card":{"construct":..,
  "evidence_status":..,"reference":..,"known_failure_modes":..,"interpretation":..,"text":..},"relations":[...9]}`
- `--all`: `{"schema":"midigenesis.r6.metric_cards.v1","count":118,"cards":[<card document>...]}` in registry order.
- Errors: no id and no `--all`, or an id with `--all` → `studio.usage.metric_id` (exit 2); more than one id →
  `studio.usage.params` (exit 2, the catalog parameter schema, MG-684); id not registered →
  `studio.validation.unknown_metric` (exit 5); no card printed.

## Studio: `studio analyze seeds` (additive)
Every `metrics[]` row has `evidence_status` (required in the output schema).

## MCP: `metrics.catalog` (additive)
Every item has required `card` (object with the six string keys above, all required). Name, input schema, side effect
and capabilities unchanged.

## GUI: Compare metrics view
Metric cell (column 0) of each row: tooltip line 1 = card text, then the existing direction/range line; accessible
description = card text; on current-cell change by keyboard the status line (`compareMetricsStatus`) = card text.

## Card text
`Validity: <status>. <interpretation>. Construct: <construct>. Evidence: <reference>. Known failure modes: <failure modes>.`
