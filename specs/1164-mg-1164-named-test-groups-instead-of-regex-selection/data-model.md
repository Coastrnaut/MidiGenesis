# Data model: MG-1164

- **NamedGroup**: name (label or preset), plain description, command, selected test names. Labels: `governance_docs`,
  `tier_fast`, `tier_gate`, `tier_extended`, `tier_release`. Presets: `<configure-preset>-governance-docs` per Release
  configure preset.
- **SelectionComparison** (`evidence/<preset>.before.txt`, `.after.txt`, `diff-counts.tsv`): sorted names from
  `ctest --preset <p> -N`; `diff-counts.tsv` = `preset<TAB>added<TAB>removed`, all 0.
- **MaintainedEngineeringDoc** (`tests/governance/test_selection/maintained-engineering-docs.txt`): the 10 RP-227
  engineering-owned docs/lab paths, one per line.
- **ExceptionEntry**: the gate's tool-built exact-name waiver exclusion; **ExcludedPath**: path and rule
  (`research-doc`, `record`, `specs`).
- **Finding**: `file:line: <rule>` with rules `ctest-pattern-arg`, `preset-pattern-filter`, `grep-pattern-command`,
  `label-contained`, `governance-docs-label-mismatch <name>`.
