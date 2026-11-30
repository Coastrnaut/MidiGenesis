# Data model: MG-200

## ToolCatalog (JSON, `toolCatalog()`)

| Field | Meaning |
|---|---|
| `tool_contracts` | registry size |
| `distinct_operations` | tool_contracts - variants |
| `aliases` | array of `[a, b]` name pairs (must be empty) |
| `variants` | array of `{tool, variant_of}` |
| `tools` | array of `{name, title, side_effect, capabilities, required, optional, variant_of}` sorted by name |
| `strategies` | `{generator_strategies, mutation_operators, crossover_kinds, arrangement_templates}` from discovery tools |
| `metrics` | `metrics.catalog` total (reported, not counted) |
| `target` | `{required: 100, counted_kind: "generator_strategies", counted: N, met: bool}`; met requires N >= 100, distinct ids and no aliases |
