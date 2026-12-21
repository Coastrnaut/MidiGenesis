# Data model: MG-2561 (report schema mg.studio.baseline.v2)

v2 = v1 fields, plus:

- `claim`: {`status`: "measured" | "withheld", `reason`: non-empty text}. `withheld` iff `metadata.loaded_host`. Withheld reason names `load_before`, `load_after` and states no performance or optimisation claim may be drawn.
- journey `edit_growth` (required in v2, exactly once): `name`, `description`, `status`; when ok: `edits` (int >= 1), `step` (int >= 1, divides edits), `samples` (array of (edits/step)+1 objects {`edits`: 0, step, 2*step, ... edits; `working_set_bytes` > 0; `private_bytes` > 0}), `growth_working_set_bytes` (last - first, may be negative), `growth_private_bytes` (last - first), `growth_private_bytes_per_edit` (growth_private_bytes / edits, rounded to 0.01), `output_hash` (64 lowercase hex). No p50/p95.
- The six MG-542 journeys: unchanged.
