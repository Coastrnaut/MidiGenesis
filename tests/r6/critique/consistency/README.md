# MG-749 consistency fixtures

What this is: constructed fixtures for the critique consistency test.
How to run it: nothing to run here; the critique consistency tests read them (run with `ctest --preset
windows-msvc-release`).

`fixtures.json` holds constructed slice pairs with hand-derived counts of unchanged slices and flips (definition in the
file's note): identical lists, a median shift that flips an unchanged slice, a value change within and beyond the 0.005
precision, and slices that are unknown on one side or whose phrase bounds moved (never unchanged).
