# Data model: MG-1551

`studio lab rank` result additions (only when the option is given):
- `weight_profile`: {`name`, `version`, `label` = "developer preference, not a quality score", `weights`: [{`metric`,
  `weight`}] sorted by metric}
- `previous`: {`source` ("weights" | "profile"), `name` (profile only), `objectives`, `order`: [ids]}
- `current_order`: [ids]
- `rank_reversals`: [{`a`, `b`, `previous`: [pos a, pos b], `current`: [pos a, pos b]}] (1-based)
- `summary`: [lines]

`studio lab critique-loop --mode a1` result additions:
- `changed_notes`: {`added`, `removed`, `changed`, `total`}
- `regenerate_offer` (total 0 only): {`message`, `command`}
- `summary`: [lines]
