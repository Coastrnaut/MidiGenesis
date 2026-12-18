# Contract: lead map (MG-3684)

## studio chart analyze
`studio chart analyze CHART --dialect industrial --weights PROFILE --lead-title NNN [--original O] [--json]`
- `--lead-title` (param lead_title, string `^[0-9]{3}$`): exclusive with `--lead-lane`; industrial only. Violations:
  `studio.usage.chart` (exit 2) from the CLI, `chart.analysis.lead_title` from the core.
- mapped: as `--lead-lane <lane>`, plus `lead_map`. unknown/absent: report succeeds, `leads` empty, melody metrics
  `"unknown"`, plus `lead_map`.
- Without `--lead-title` the report is unchanged.

## accept.py contract
- `"lead": "map"` with `"dialect": "industrial"` and a three-digit `"title"`: the lane comes from the map.
- verdict gains `"lead_map": {"title","lane","state","map_sha256"}`.
- `error` reasons: `lead_map: title NNN unmapped (unscored)`, `lead_map: title NNN absent (unscored)`,
  `lead_map: stale map (sha256 differs from MANIFEST)`, `lead_map: industrial only`, `lead_map: title must be three digits`.

## Manifest
- row id `factory.leadmap.industrial`, kind `factory.leadmap`, path `resources/factory/industrial/lead-lanes.tsv`,
  consumer mg_core, mode embed.
