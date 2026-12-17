# Quickstart: MG-3643

1. Build Release through the build token (`agent-ninja-release`).
2. `ctest --preset agent-ninja-release -R "mg3643|^catalog\." --timeout 900` (test pool).
3. Expected: the three `catalog.mg3643_seq_recurrence_*` cases pass; `catalog.f08_params` and `catalog.f09_matrix`
   report fresh with the `seq_recurrence` rows; existing fingerprints unchanged.
4. The fixtures case prints one line per fixture and seed: recurrence before/after and entropy delta.
5. Research's fixtures: drop them into `tests/catalog/seq_recurrence/research/` (see README); the fixtures case runs
   every `*.notes` file there with the same rule.
