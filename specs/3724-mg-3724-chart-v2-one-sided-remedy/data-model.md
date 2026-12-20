# Data model: credited families in a check

`v4` in `mg.target.check/1` gains:
- `graded_own`: the edit's own single-song graded value (what `target score` gives).
- `credited`: `{rule: "parent_families_capped/1", capped: ["energy_arc","hook_development"], families: [...], graded}`;
  each family row: `family`, `own` (number or null when unscored in the edit), `parent`, `credited`, `capped` (bool).
  Only parent-scored families appear; `left_out` lists families scored in the edit but not in the parent.
- `graded` = `credited.graded`; `chart` = `gate_value` x `graded`.
`v1` and `target score` output are unchanged.
