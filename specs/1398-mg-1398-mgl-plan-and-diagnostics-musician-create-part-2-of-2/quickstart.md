# Quickstart: plan-level decompile (MG-1398)

1. `midigenesis mgl compile song.mgl --seed 7 --project song.mgproj`
2. `midigenesis mgl decompile song.mgproj --out back.mgl` gives the engines, themes and harmonies of song.mgl.
3. `midigenesis mgl compile back.mgl --seed 7 --out back.mid` gives the same notes.

Test: `ctest -R mgl.decompile.plan_level_roundtrip` (run deferred to the final test run).
