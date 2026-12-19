# Contract: ARRANGE ENERGY and `mgl contrast`

MGL: `ARRANGE ENERGY` (statement, once). JSON `"arrange": "energy"` (the only value, like `"channels": "repeat"`).

CLI: `midigenesis mgl contrast PLAN [--seed N] [--json]`; exit 0 or the compile's exit code; writes no file.

Text: one block per pair: `pair VERSE -> CHORUS energy 0.2 -> 0.8 playing 2 -> 3[ contrast_below_intent]`, then one
line per track: `  KEYS onsets/beat 1.00 -> 2.00 velocity 70.0 -> 95.0 range 60..72 -> 60..84 plays yes -> yes`.

JSON: `{"seed":N,"pairs":[{"from":{...},"to":{...},"contrast_below_intent":bool}]}` with section objects
`{"name","energy","playing","tracks":[{"name","role","onsets","onsets_per_beat","mean_velocity","low","high","plays"}]}`.

Compile note: `mgl.compile.energy_arranged` "ARRANGE ENERGY: R cells rest, T thinned, D doubled".
