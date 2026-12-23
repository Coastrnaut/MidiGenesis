# Contract: harmony.apply cadence rows and preview (additive)

Input adds `preview` (boolean, default false). Output adds `cadence` (array of section cadence rows, data-model.md),
`truncated` (bool) and `cadence_note` (string). With `preview: true` the output has `preview: true`, `project_id`, `base_revision`,
`chords_changed`, `cadence`, `truncated`, `cadence_note`, `provenance` and no `candidate_id`/`revision`; the required
list of the output schema becomes ["project_id","base_revision","chords_changed","provenance"] plus candidate fields only
when not a preview (documented with `oneOf`-free wording: "present unless preview"). Refusals unchanged
(`mcp.harmony.locked_bar`, `mcp.harmony.unknown_harmony`, transaction errors).
