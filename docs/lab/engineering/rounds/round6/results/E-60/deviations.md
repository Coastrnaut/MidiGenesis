# Deviations E60

- E60 method note: workspaces are created with `midigenesis_ws import SONG --into DIR --format mgl --seed 20261203` (the studio catalog's documented setup for a {project}; no studio command creates a workspace), run by the runner's ctx.workspace_import; the head is read with `studio info` and edits go through `studio edit apply`.
- E60 method note: the entry's `studio do` is read as the studio CLI; every edit uses the R6-067 edit-op command `studio edit apply --ops FILE --base-revision BASE`, the studio command that takes a base revision.

<!-- mg-deviation-report:begin -->
## Generated deviation report

Registry: internal. Entry E60 sha256 3d9fbb96770576e838b1fc485990d355a0d1f3389dd299a727f272ad8866d15f is frozen in scripts/experiments/frozen.json of this repository (driving commit 3b30d4a9b24cd65b24980afd7a4dd8822cbb1bed, run started 2026-12-10T18:29:16Z); no third-party registry was used.

none

Not declared (not checked): arms (D1, X1); intervals (D3); unit (D4); fault_classes (D5); predictions (D8); parameters (D9); registration (D10); exclusion_rules (X2); primary_metric (X4); max_units (X5); seeds (X6)
<!-- mg-deviation-report:end -->
