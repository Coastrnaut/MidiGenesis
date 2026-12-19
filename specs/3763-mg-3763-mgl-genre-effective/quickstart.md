# Quickstart: MG-3763

1. Plan: `MGL 1`, `GENRE FUNK`, `SECTION A 4 BARS`, `TRACK BASS { ROLE BASS }`, `TRACK GTR { ROLE GUITAR }`.
2. `midigenesis mgl compile plan.mgl --out plan.mid` prints four `mgl.compile.genre_default` notes; the MIDI has
   programs 33 and 27.
3. `ctest --preset agent-ninja-release -R "core\.mgl_genre_defaults_mg3763|cli\.mgl_genre|cli\.mgl_(coverage|examples)_drift"`.
