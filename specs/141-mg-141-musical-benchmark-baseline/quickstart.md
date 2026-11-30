# Quickstart: MG-141
1. `ctest --preset windows-msvc-debug -R benchmark.round1` → both pass (also Release and core presets).
2. Mutation check (unittest): editing one song hash in a temp copy makes `check` fail with `DIFF songs[...]`.
3. Read `docs/benchmarks/round1-audit.md` for metric classes, redundancy and near-duplicate candidates, known gaps.
