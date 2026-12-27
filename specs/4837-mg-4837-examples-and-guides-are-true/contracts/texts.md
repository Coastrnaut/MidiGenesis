# Contract: corrected texts

| Place | Before | After |
|---|---|---|
| grammar.md, harmony example (both copies) | `REGISTER C3..G4` | `REGISTER C3..D5` |
| grammar.md, header example (both copies) | OUTRO without harmony | `HARMONY loop` |
| grammar.md, VOICING in the older copy | is recorded; validation warns because engines voice the chords | the full description of the first copy |
| grammar.md, repeats | repeats a group | repeats a group (`x1` to `x64`) |
| grammar.md, CADENCE | (nothing on a narrow register) | a track whose REGISTER has no room misses the target; compile and `validate --lint` name it |
| grammar files, `genre` | It is recorded and changes no note. | A track with no ENGINE, THEME, IN material or PATCH takes the preset's engine for its role, and a track with no INSTRUMENT or PROGRAM its instrument (note mgl.compile.genre_default). |
| grammar files, `repeat_count`; hint of `mgl.parse.bad_repeat` | x1..x999999 | x1..x64 |
