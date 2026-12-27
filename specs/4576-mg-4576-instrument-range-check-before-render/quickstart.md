# Quickstart: check MG-4576

1. A chart with VIBES on E3 F3 F6 in two bars: `midigenesis chart lint FILE --dialect funk` names E3, bar 1, 2 notes.
2. Write the made-up map of the contract and add `--keymap MAP`: A5 (81) on GTR is named as silent, G#5 (80) isn't, C#6 (85) is "not tested".
3. Add `--kit` with any other file: one line says that the map belongs to another kit, and no key is named.
4. `midigenesis midi-export` gives the same lines; the song's hash is as before.
5. `ctest -R "mg4576|factory_judge|must_sound"`.
