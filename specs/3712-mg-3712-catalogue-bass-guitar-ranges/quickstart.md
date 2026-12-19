# Quickstart: MG-3712

```text
ctest --preset agent-ninja-release -R "mg_3712|gate_reasons|theory|analysis|chart|gate" --timeout 900
```

Expected: `core.mg_3712_catalogue_ranges` prints `catalogue_ranges_check: OK checks=N` (N counts every check; 48 of them are the planted range checks), the two
gate texts (`picked_bass ... from PROGRAM 34`, `distortion_guitar ... from PROGRAM 30`) and the unchanged existing
entries; `gate_reasons_check` passes with the uncatalogued examples on PROGRAM 87.

Equivalence (outside the repository): see plan.md; result in `evidence/equivalence.md`.
