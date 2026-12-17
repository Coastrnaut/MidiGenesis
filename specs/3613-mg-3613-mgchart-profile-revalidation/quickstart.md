# Quickstart: verify MG-3613

1. `ctest --preset agent-ninja-release -R "^catalog\.f06_profiles$"` passes.
2. `mg_core_tests catalog_verify_tool profiles <scratch>/profiles.tsv` prints
   `profiles: 175 (attack-motion 47), lanes 4, runs 700: changed 530, no-op 88, role-gated 64, refused 18` and
   `profiles: 0 contract violations, 0 nondeterministic`.
3. SHA-256 of the written table equals the private record
   C:/GIT/MidiGenesis-tmp/f-programme/F06/profiles.tsv = ec2e51af2de9214f72b7899e8216fa69f689cdf597daa5bc265e0ee8f19da2d1.
4. F06-summary.md (sha256 in tasks.md notes) names field locks and rounded-away changes as not exercised and states the
   MG-3605 comparison; tests/catalog/overlap.tsv has 13 rows with "profile changes nothing on the four synthetic lanes".
