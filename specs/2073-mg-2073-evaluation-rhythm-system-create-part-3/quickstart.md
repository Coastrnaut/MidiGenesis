# Quickstart: MG-2073

1. `midigenesis generate --preset pop --seed 4 --bars 16 --drums-follow-parts --out follow.mid` prints the notes of [the contract](contracts/drums-follow-parts.md).
2. Tests: `ctest -R "^(backlog\.cap_0477c\.ac0[12]_.*|cli\.beat_feel)$"`.
