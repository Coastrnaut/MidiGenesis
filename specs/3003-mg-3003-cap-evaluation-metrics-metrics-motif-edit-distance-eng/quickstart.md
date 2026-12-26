# Quickstart: MG-3003

1. Build `mg_core_tests midigenesis` through the build token.
2. `ctest --preset agent-ninja-release -R "^(analysis\.motif_reference_(reference|theme|planted)|core\.metrics_identity_w1|cli\.analyze_motif_reference)$"` - all pass.
3. `midigenesis analyze song.mgproj` shows `motifReference` ([contract](contracts/motif-reference.md)); `analyze --all` does not.
