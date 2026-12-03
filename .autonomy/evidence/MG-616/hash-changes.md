# MG-616 fixture hash changes

Old hashes: tests/fixtures/mgl/corpus/corpus.json on main 01480aaf (MG-615 and MG-619 merges kept them).
New hashes: seed-1 compile of the repaired plans (identical to the `midiSha` of test_mgl_corpus, which passes against them). Each changed entry in corpus.json also carries `previous_midi_sha256` and `pin_change`.

| plan | old midi_sha256 | new midi_sha256 | reason |
|---|---|---|---|
| songs/pop_bright_window.mgl | 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e | 28cd51143d0e94b31650af3f2aff59fb0ec5e76ecdc99acb6973edc986b21fb8 | lead range: LEAD REGISTER D4..D5 (contour_arch spanned MIDI 36..96); lint: KEYS REGISTER C3..C5, PAD REGISTER G4..G6 (KEYS and PAD shared one sustained band) |
| songs/rock_iron_road.mgl | d26a6c52034a9dc3334a3bdbe9181fc2e4a9b882ae60a61d7900105d8446b7ac | 75812207f7363d9172faa1ceeced1d20872f42c246b2a0e64dcd3a1b3a7dbac8 | lead range and trill: LEAD REGISTER E4..E5 (36..96 sweep), SOLO override beam_search_melody -> motif_interpolation (3-pitch trill); lint: GUITAR REGISTER E2..E4 |
| songs/house_night_signal.mgl | 87cc6ea38914ceee5fb58ceb6896b66ad27104f1cdf22c0203559984b233c9f6 | 24da65ade987abfc17edb83cbad3fbc04b543b0851cfb2f9ce86e4e4ca6a313f | lead range: LEAD REGISTER F4..F5 (markov_order2 spanned 43..77); lint: ARP REGISTER C3..C5, PAD REGISTER F4..F6 |
| songs/lofi_rain_study.mgl | f71dde64b6d5ea442fb0f2c6d8d88643579c0e1da1a801c1bd129f16f0d0d207 | 194420474429e02df69c4e894da831a53078d47e1875a5d23e7d701a95042454 | gate: BASS REGISTER D1..D3 -> E1..E3 (MIDI 26 below synth_bass 28); lint: KEYS REGISTER C3..C5 |
| songs/jazz_late_set.mgl | a238a6492e5d6ff2571787a7b58593f90eead2e1a790328f7b1fe742e51a72fa | 8d901967e94d288ab3e46fe65cb8f735b89c8b675bce04d28010f6abe547cb57 | gate: BASS Bb0..Bb2 -> F1..F3 (MIDI 26); trill: SAX beam_search_melody -> search_cadence_target with REGISTER D4..D5; lead range: TRUMPET REGISTER F4..F5 (36..96); lint: PIANO REGISTER F2..F4 |
| songs/ambient_tidal_glass.mgl | 5d015ee18f1375a5d60bfed6fcb47aed247f44067a4246a92cdfd9d43fba43bb | e45e8f41bb77e9b666db0cc99756c812dccaee42742b3a41d2f42cffc4898c65 | lead range: GLINT REGISTER A4..A5 (lorenz_melody spanned 37..95); lint: PAD REGISTER E4..E6, BELLS REGISTER C3..C5 |
| songs/folk_hill_country.mgl | 7c76b119016d963278857e8e44d2a9589d38185e85ec2792da0090b60643eb9d | 0320d41b02208786d6e40836ed4d3031a2a5947a8c65306ca69f3146ed8b109d | lead range: WHISTLE REGISTER D5..D6 (contour_ascending spanned 37..95); lint: GUITAR REGISTER D3..D5 |
| songs/cinematic_northern_gate.mgl | 7f0968813ac03d271470cbfe589dcab5e79ada236f612bd74d1ea30197022c47 | 27f49fd074d9b49f9318e4b0e8674678196f408faba7985d7a7fea704797e482 | gate: LOW REGISTER C1..C3 -> E1..C3 (bass_pedal on MIDI 24); lint: STRINGS REGISTER C4..C6, OSTINATO REGISTER C2..C4, COUNTER REGISTER G3..G5 |
| songs/latin_salt_harbor.mgl | 12fe390a7a3e51edf98bed8f08adaac3fc0d0e3afe4203eaaa21d6a28d5d929f | 092ae091330c368776a1782688baecf68441f3eb05f1303d86c1cb79daab9616 | lead range: FLUTE contour_wave -> search_cadence_target with REGISTER A4..A5 (36..96 sweep, stepwise 0.08); lint: PIANO REGISTER D3..D5, BRASS REGISTER D3..D4 |
| exercises/ex11_walking_bass.mgl | 5d4e3b70f4d8461ee433d7757d93b19f4ff78c808be511622c22474315fa95a0 | c5bbd5ccde9c5de0fd7fa482c4ebaa8dd0336b9fb724c1138d3b1274126a35e2 | gate: BASS REGISTER Bb0..Bb2 -> F1..F3 (walking bass on MIDI 24); lint: PIANO REGISTER C3..C5 |

Unchanged: the other 11 exercises (ex01..ex10, ex12) keep their pins.

New pin: tests/fixtures/round5/pre-repair/pop_bright_window.mgl keeps the OLD pop hash 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e (text SHA-256 over LF bytes 31a074eafc6a83d78b2493c3feb43ae8c9b281264e214fdf77439fe8d7141d9b), for MG-620.

Other places that use corpus output:

- tests/CMakeLists.txt `cli.mgl_corpus_validate_song`, `cli.mgl_corpus_song_a/_b`, `cli.mgl_corpus_reproduce`: compile jazz_late_set twice and compare the files; no hash pinned; rerun green.
- tests/core_standalone/mgl_lint_check.cpp corpus block: was a pre-MG-616 baseline (59 findings over 21 plans); now asserts the repaired plans report only the listed theme findings (see lint-after.txt).
- docs/benchmarks/perf-baseline-v1.json `mgl_compile_corpus_song`: times compiling jazz_late_set; no hash; the workload changed (SAX engine, registers), so a re-baseline by the lead may be wanted; not re-measured here.
- tests/unit/test_mgl_robustness.cpp skips /corpus/songs/ for mutants and reads exercises only for fuzzing (ex11 still compiles).
- Parallel features: if a later merge changes compiled bytes (e.g. MG-621 engines), re-pin by compiling at seed 1; the reasons above stay valid.

## Pre-repair copies (tests/fixtures/round5/pre-repair/pre_repair.json)

| file | text_sha256 (LF) | midi_sha256 (seed 1) | negative oracle | kept for |
|---|---|---|---|---|
| pop_bright_window.mgl | 31a074eafc6a83d78b2493c3feb43ae8c9b281264e214fdf77439fe8d7141d9b | 3f25f949a6883c7cdf56741a9eec287867c77c84bb2363db0ed905c995774e4e | lead span > 24 | MG-620 |
| lofi_rain_study.mgl | 3f15704b2070a848d567f2d037cd1df1d664532c39811f059aaa380556eb7186 | f71dde64b6d5ea442fb0f2c6d8d88643579c0e1da1a801c1bd129f16f0d0d207 | fails the hard gate | MG-622 `core.melody_guards` (needs a gate-failing song; the repaired corpus lofi passes) |

Both are byte copies of the corpus songs at 01480aaf (identical to main before the repair).
