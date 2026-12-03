# MG-616 fixture hash changes

Old hashes: tests/fixtures/mgl/corpus/corpus.json on main 01480aaf (unchanged by the MG-612 merge).
New hashes: seed-1 compile of the repaired plans (identical to the `midiSha` of test_mgl_corpus, which passes against them).

| plan | old midi_sha256 | new midi_sha256 | reason |
|---|---|---|---|
| songs/pop_bright_window.mgl | 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e | 409f0d0a9597c0f0a44995d9bfad3fe8f3563479e2929341f09ac994b8323425 | LEAD REGISTER D4..D5 (contour_arch spanned MIDI 36..96) |
| songs/rock_iron_road.mgl | d26a6c52034a9dc3334a3bdbe9181fc2e4a9b882ae60a61d7900105d8446b7ac | 303f9c93d7c335cdf1e11135db008623b39a8b727a7a126e2d25680253144cde | LEAD REGISTER E4..E5 (36..96 sweep); SOLO override beam_search_melody -> motif_interpolation (3-pitch trill) |
| songs/house_night_signal.mgl | 87cc6ea38914ceee5fb58ceb6896b66ad27104f1cdf22c0203559984b233c9f6 | 5132347b2ab62726e42cf45d56ccfffc275d1cdb795a1a6bfe3bd40ee4e1fdd1 | LEAD REGISTER F4..F5 (markov_order2 spanned 43..77, 34 semitones) |
| songs/lofi_rain_study.mgl | f71dde64b6d5ea442fb0f2c6d8d88643579c0e1da1a801c1bd129f16f0d0d207 | 56f30385b3a38c86eaac391299236525886eaf7158c6736cb010f1442e7062bb | BASS REGISTER D1..D3 -> E1..E3 (gate.range: MIDI 26 below synth_bass 28) |
| songs/jazz_late_set.mgl | a238a6492e5d6ff2571787a7b58593f90eead2e1a790328f7b1fe742e51a72fa | 819035630e07c98cb3467027a3c8d38696e954b5ce6a55919730ccb814b06138 | BASS Bb0..Bb2 -> F1..F3 (gate.range: MIDI 26); SAX beam_search_melody -> search_cadence_target + REGISTER Bb3..Bb4 (semitone trill 38..46); TRUMPET REGISTER F4..F5 (36..96 sweep) |
| songs/ambient_tidal_glass.mgl | 5d015ee18f1375a5d60bfed6fcb47aed247f44067a4246a92cdfd9d43fba43bb | 604e69f2d3415daacdec1c8e7b22462c7595d17f61c8a59fda24dce4012eb17f | GLINT REGISTER A4..A5 (lorenz_melody spanned 37..95) |
| songs/folk_hill_country.mgl | 7c76b119016d963278857e8e44d2a9589d38185e85ec2792da0090b60643eb9d | 7ee02e5979384e36ce1a086a1b06f6b6655cd9ef40a490915837743a75d9d573 | WHISTLE REGISTER D5..D6 (contour_ascending spanned 37..95) |
| songs/cinematic_northern_gate.mgl | 7f0968813ac03d271470cbfe589dcab5e79ada236f612bd74d1ea30197022c47 | f612636c7cab4069512d46838a97d9d859bbd7e2df8d9d216e14cc8d2ae2b06a | LOW REGISTER C1..C3 -> E1..C3 (gate.range: bass_pedal on MIDI 24) |
| songs/latin_salt_harbor.mgl | 12fe390a7a3e51edf98bed8f08adaac3fc0d0e3afe4203eaaa21d6a28d5d929f | 6a571529e133dc4707038c66a0d65d1b7c76a1262bcfd8a6542d5ed4848770c0 | FLUTE contour_wave -> search_cadence_target + REGISTER G4..G5 (36..96 sweep, stepwise 0.08) |
| exercises/ex11_walking_bass.mgl | 5d4e3b70f4d8461ee433d7757d93b19f4ff78c808be511622c22474315fa95a0 | 41eef9d9220cb9ab909beb90f5c3cbb759869348bba4c7f3749954e9d9b95aff | BASS REGISTER Bb0..Bb2 -> F1..F3 (gate.range: walking bass on MIDI 24) |

Unchanged: the other 11 exercises (ex01..ex10, ex12) keep their pins.

New pin: tests/fixtures/round5/pre-repair/pop_bright_window.mgl keeps the OLD pop hash 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e (text SHA-256 over LF bytes 31a074eafc6a83d78b2493c3feb43ae8c9b281264e214fdf77439fe8d7141d9b), for MG-620.

Other places that use corpus output:

- tests/CMakeLists.txt `cli.mgl_corpus_validate_song`, `cli.mgl_corpus_song_a/_b`, `cli.mgl_corpus_reproduce`: compile jazz_late_set twice and compare the files; no hash pinned; rerun green.
- docs/benchmarks/perf-baseline-v1.json `mgl_compile_corpus_song`: times compiling jazz_late_set; no hash; the workload changed (SAX engine), so a re-baseline by the lead may be wanted; not re-measured here.
- tests/unit/test_mgl_robustness.cpp skips /corpus/songs/ for mutants and reads exercises only for fuzzing (ex11 still compiles).
- Parallel features: if MG-615 (theme tagging) or MG-621 (engines) change compiled bytes on merge, re-pin by compiling at seed 1; the reasons above stay valid.
