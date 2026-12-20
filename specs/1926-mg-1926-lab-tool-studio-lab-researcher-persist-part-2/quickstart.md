# Quickstart: MG-1926

1. Build `mg_oracle_metric_family`.
2. `mg_oracle_metric_family hand tests/oracles/metric_family/hand/planted_song.json` -> lines include
   `pitch.range_semitones\t7` and `pitch.class_entropy_weighted\t1.5`.
3. `ctest --preset agent-ninja-release -R "^governance\.oracle_independence$"` passes with "hand-checked planted value: 2/2".

Result (2026-12-20, slot 6, Release Ninja build): `mg_oracle_metric_family hand` printed `pitch.range_semitones 7.0` and
`pitch.class_entropy_weighted 1.5` ("oracle 7.0, hand 7.0: ok", "oracle 1.5, hand 1.5: ok");
governance.oracle_independence and oracle.metric_families passed (37/37 in the oracle run).

Governance (2026-12-20, slot 6): governance.r6_test_honesty (test honesty: OK tests=2024), governance.cmake_script_policy (506 scripts), governance.gate_core_step_dropped_list(_selftest) and governance.interface_index (921 rows, 0 defects) passed.
