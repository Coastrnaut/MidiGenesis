# Research: MG-3547

Two questions are asked in the code, and each keeps its own answer for songs without a tuning:

- **R1, "which notes may this role play?"** (`defaultInstrumentFor(role)`): AI phrase, evolution, both catalogs, variations, regeneration. New: `roleRangeInSong(song, role, program)`.
- **R2, "which notes may this role with this sound play?"** (`instrumentForTrack(role, program)`): register planner, voice checker, theory report. They take `instrumentInSong` of MG-3538.
- **R3, the plan has no song yet**: the register plan asks `planTuning(plan)` and then the same `tunedRange`.
- **R4, left as they are**: `song.cpp`, `recipes.cpp`, `pipeline.cpp`, `discovery_lab.cpp`, `strategy_browser.cpp` choose an instrument for a new part; `coverage.cpp` describes the list.
