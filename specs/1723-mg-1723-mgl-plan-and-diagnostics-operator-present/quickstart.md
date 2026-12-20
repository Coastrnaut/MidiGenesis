# Quickstart: MG-1723

1. Build `midigenesis` (agent-ninja-release).
2. `midigenesis mgl validate tests/fixtures/mgl/mg1723/grammar_2.mgl --lint`: CADENCE once, last line
   `lint ... errors=0 warnings=2 notes=0`.
3. `midigenesis mgl compile tests/fixtures/mgl/mg1723/tempo_112.mgl --out t.mid` then `midigenesis mgl decompile t.mid`:
   `TEMPO 112`.
4. `midigenesis mgl validate tests/fixtures/mgl/mg1723/flat_theme.mgl --lint`: the finding says `Bb4`.
5. `ctest --preset agent-ninja-release -R "backlog.cap_0264|mgl.cli"`.
