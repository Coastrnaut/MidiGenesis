# Quickstart: recipes (MG-1068)

From the slot root, after a Release build (`agent-ninja-release`, outputs in `build/windows-msvc-ninja/Release`):

1. `midigenesis recipes list` -> five lines (pop, rock, lofi, rnb, trap first sketches) and `5 recipes`.
2. `midigenesis recipes validate pop_first_sketch` -> `valid pop_first_sketch v1`, exit 0.
3. `midigenesis recipes validate --file tests/fixtures/recipes/bad_pairing.json` -> `[recipe.role_pairing] roles[1].strategy: ...`, exit 5.
4. `midigenesis recipes compose pop_first_sketch --seed 7 --out sketch.mid --manifest sketch.json` -> MIDI + manifest.
5. `mg_oracle_recipe sketch.mid tests/fixtures/recipes/first-sketch-expect.json pop_first_sketch` -> `recipe oracle ok`.
6. Tests: `ctest --preset agent-ninja-release -R "recipe|^(governance|docs)\."`.
