# Contract: MG-635 genre presets

- `gen::genreProfiles()` returns 57 entries; entries 0..51 unchanged; 52..56 are pop, rock, lofi_hiphop, rnb, trap.
- `gen::findPreset(id)` / `gen::findGenreProfile(id)` succeed for the five ids; unknown ids still fail with
  `song.unknown_preset`.
- `GenreProfile::bands`: `std::vector<GenreBand>`; empty for entries 0..51.
- `analysis::weightProfileFor(id)` succeeds for the five ids; `genreWeightProfiles()` entries 0..9 unchanged.
- `midigenesis presets` prints 57 lines plus "57 presets".
- Fixture contract: `tests/fixtures/mgl/genres/<id>.mgl` lints with 0 errors, compiles, and
  `analysis::hardGate(composition, {declaredRegisters from the plan})` passes.
- CTest `core.genre_presets` prints `genre_presets_check: OK` on success, one `FAIL ...` line per violation.
