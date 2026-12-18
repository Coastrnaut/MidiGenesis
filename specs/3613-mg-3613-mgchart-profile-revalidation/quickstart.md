# Quickstart: verify MG-3613

1. `ctest --preset agent-ninja-release -R "^catalog\.f06_profiles$"` passes.
2. `mg_core_tests catalog_verify_tool profiles <scratch>/profiles.tsv` prints
   `profiles: 175 (attack-motion 47), lanes 4, runs 700: changed 530, no-op 88, role-gated 64, refused 18` and
   `profiles: 0 contract violations, 0 nondeterministic`.
3. SHA-256 of the written table equals the private record
   C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv = ec2e51af2de9214f72b7899e8216fa69f689cdf597daa5bc265e0ee8f19da2d1.
4. F06-summary.md (sha256 in tasks.md notes) names field locks and rounded-away changes as not exercised and states the
   MG-3605 comparison; tests/catalog/overlap.tsv has 13 rows with "profile changes nothing on the four synthetic lanes".

## Re-verification (2026-12-18, slot-6, feat/mg-3612-3614)

Base: proto/1217 04e217e1b, Release build. `/speckit-converge` found no gaps, and tasks.md is unchanged (T001-T012 hold).

Results:
- `catalog.f06_profiles` passes: 0 contract violations, 0 nondeterministic.
- A fresh `catalog_verify_tool profiles` run gives 816 rows.
- The private table F06/profiles.tsv has 700 rows (530 changed, 152 no-op, 18 refused). All 700 reproduce byte for byte in the fresh run.
- The 116 extra rows are later MG-3645 re-pitch profiles (29 ids x 4 lanes). So the whole-file SHA-256 now differs from the private record. The record still matches the gated build that SC-005 names.
