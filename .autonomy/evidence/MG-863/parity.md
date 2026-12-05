# MG-863 (R6-287) parity record: Python oracles vs C++ oracle `mg_oracle_stats`, before deletion

Revision of the compared tree: `f912b2330` (branch feat/mg-863-oracles-part3, main 6f907ba04 merged).
Product programs for both: `build/windows-msvc/Release/mg_core_tests.exe` (metric_tool, study_tool, validity_tool) and
`build/windows-msvc/Release/midigenesis.exe` (Release, this slot); reference bundle `build/windows-msvc/cli-artifacts/Composition_cli`.
Python: the registrations before this feature (`python -I tests/oracles/<oracle>.py ...`, Python 3.12.10). C++:
`mg_oracle_stats check <kind> <work>` after the driver `tests/oracles/stats/StatsOracle.cmake` ran the planned product
steps, `mg_oracle_stats reference-song|math|euclid|xoshiro`.
Planted defects: Python gets them through a scratch runner (not committed) that runs the real product program and changes
one value of its JSON output in memory; C++ gets the same plant with `check ... --perturb <case>:<field>:<delta>` or a
work folder without the output. The reference-song plant is a bundle copy whose musical_structure.json says 159 bars,
given to both.

## Datasets (FR-003)

The study and validity datasets the C++ oracle plans (seeded Python `random` emulation, seed 20261130) are identical
to the Python oracles' datasets: `python-datasets-study.txt` vs `cpp-datasets-study.txt` (105 product calls) and
`python-datasets-validity.txt` vs `cpp-datasets-validity.txt` (77 datasets, alpha at two levels = 110 calls);
both diffs (`datasets-*.diff`) are empty, including the exact `repr` strings of the Holm p-values.

## Verdicts

| Case | Python exit | Python result | C++ exit | C++ result | Same defect lines |
|------|-------------|---------------|----------|------------|-------------------|
| calibration, current tree | 0 | 333 targets, 0 mismatches; pooled 0.9542410714285714 | 0 | same | yes (logs byte-identical) |
| calibration q50 +1e-6 (beyond 1e-9) | 1 | `MISMATCH common_practice/harmony.scale_alignment q50 1.000001 != 1.0`, 1 mismatch | 1 | same | yes (logs byte-identical) |
| calibration q50 +1e-12 (within) | 0 | 0 mismatches | 0 | 0 mismatches | yes (logs byte-identical) |
| calibration output missing/empty | 1 | JSONDecodeError traceback (no pass) | 2 | `cannot read .../calibrate.json` (no pass) | both fail; C++ names the file, exit 2 per contract |
| ranking, current tree | 0 | 240 candidates x 2 policies, 0 mismatches | 0 | same | yes (logs byte-identical) |
| ranking incomparable/s1000 front +1 | 1 | `incomparable: s1000 front 6 != 5`, 1 mismatch | 1 | `... front 6.0 != 5`, 1 mismatch | yes (same case and value; int vs float rendering only) |
| study, current tree | 0 | 105 cases, 0 mismatches | 0 | same | yes (logs byte-identical) |
| study case 0 p +1e-6 | 1 | `MISMATCH signed-rank [1, 2, 3, 4, 5, 6]: ...`, 1 mismatch | 1 | `MISMATCH signed-rank case 0 [1, 2, 3, 4, 5, 6]: ...` (same tool and oracle values), 1 mismatch | yes (C++ adds the case index) |
| validity, current tree | 0 | 110 cases, 0 mismatches | 0 | same | yes (logs byte-identical) |
| validity case 0 rho +1e-6 | 1 | `MISMATCH corr [1, 2, 3, 4, 5] [2, 1, 4, 3, 5]: ...`, 1 mismatch | 1 | `MISMATCH corr case 0 ...` (same values), 1 mismatch | yes (C++ adds the case index) |
| song fit, current tree (8 songs + probe) | 0 | compared values 120, worst delta 0.0005, `song_fit_oracle: OK` | 0 | same | yes (181 lines; only the generator's echo of the work path differs) |
| song fit folk_hill_road_E FIDDLE chord_tone_time +0.05 | 1 | `folk_hill_road_E/FIDDLE/chord_tone_time: \|0.475926 - 0.426\| = 0.0499 > 0.02`, 1 failure | 1 | same line, 1 failure | yes (only the work path echo differs) |
| reference song, CLI bundle | 0 | problems [] (tempo 468750, 4/4, six sections, seven roles, WAV 301.0 s) | 0 | same values | yes (JSON indentation and path separators differ) |
| reference song, bundle with 159 bars | 1 | problems ["bar count is not 160"] | 1 | same | yes |
| math reference text | 0 | 8 lines | 0 | byte-identical | yes |
| Euclid reference text (14 cases) | 0 | 14 lines | 0 | byte-identical | yes |
| xoshiro seeds 0, 1, 2026 | 0 | 3 lines | 0 | byte-identical | yes |

Conclusion: on the current tree every C++ oracle reports the same counts (333, 240 x 2, 105, 110, 120 compared values)
with 0 mismatches, and every planted case gets the same verdict and names the same case and value. The recorded counts
and plants are in `tests/oracles/stats/parity-baseline.json`, enforced by governance.r6_oracle_stats_parity. The Python
files are deleted in the commits that switch their CTest registrations (four statistics oracles first, then song fit,
reference song, math, Euclid and xoshiro).

## Logs (sha256)

| File | sha256 |
|------|--------|
| `cpp-calibration-beyond.log` | `f9d35d5b3d4a24d705e03f7532f141b45331f51fa3d8c62ebb3bcdf2c6f44179` |
| `cpp-calibration-current.log` | `fbc2688db142e2c418e0aeac2303ac516cbbe6953fbb763ca6cb1a4284fee1b6` |
| `cpp-calibration-missing.log` | `bb57e5052a8702ee37852690f4c26f818e2410eddb15929df7a4592fe683be34` |
| `cpp-calibration-within.log` | `fbc2688db142e2c418e0aeac2303ac516cbbe6953fbb763ca6cb1a4284fee1b6` |
| `cpp-datasets-study.txt` | `9ee51534f267821c0cf810b6deb7cdf95ba7f742a411cfc1a8eeaba3f4b6586e` |
| `cpp-datasets-validity.txt` | `a931d2ed2328f53c0d5462535632cb18a088f7181818962eebb283b672b487d6` |
| `cpp-euclid.log` | `ea6d07f993cdfb1fe227ee71ac1da619087bca32fdb7f11684871088c9572ee1` |
| `cpp-math.log` | `a4aaa7f9ab37a5909d96609c2948e6be6b65035353f09a622342b7b401ed507f` |
| `cpp-ranking-current.log` | `fc86f54f7ea68a16c32af1888ab62a686a940fe2b4036eaebcb4ad2fc0781c80` |
| `cpp-ranking-planted.log` | `e4fd6919b31097c7cdaad3b145f7df7383dae5f6c2c720e8e434217a887d0892` |
| `cpp-reference_song-current.log` | `a6b42c2433d3dea96b5848f9bcf8b219e966264c2ad292ee7df0f15674f4be78` |
| `cpp-reference_song-planted.log` | `c0a5ba379f53dc9bc4a2221e5ec9a0a00bd848cd5b3189cf11981ed6f3407b1b` |
| `cpp-song_fit-current.log` | `f9d99d2742c424fbda8534578b232a01f068ac6bb81e1438b30a01aed6b4d642` |
| `cpp-song_fit-planted.log` | `82a4b1121752e47dbb706fd844df762f9e96f215fbb8819257efcd4164fed9e7` |
| `cpp-study-current.log` | `71d0ec88d32b1d57d20ed5f010eb3b636675b94d5be4dc719faf85ee8e7e7f7d` |
| `cpp-study-planted.log` | `ceeac738a40528d6c74975a2fba1f345a900c480f7c18909440eb8a9b0e140a4` |
| `cpp-validity-current.log` | `bd1f7daf489840e8187f8cc3980c19d14aaaea5ad4cdd7e8a0140239b3861343` |
| `cpp-validity-planted.log` | `d4e2184d3bd0200dbefb141fca04dc250c0eaeb57c6979eeeb3ca552d2bbe10c` |
| `cpp-xoshiro.log` | `5bfbd03c4dec64b6ee2d658058cc84f9466dda490bfe5160b5b692694fb8ca6d` |
| `datasets-study.diff` | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| `datasets-validity.diff` | `e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855` |
| `python-calibration-beyond.log` | `f9d35d5b3d4a24d705e03f7532f141b45331f51fa3d8c62ebb3bcdf2c6f44179` |
| `python-calibration-current.log` | `fbc2688db142e2c418e0aeac2303ac516cbbe6953fbb763ca6cb1a4284fee1b6` |
| `python-calibration-missing.log` | `88ad48ca5ac145f955c0f5ca8d01c32002ae97246c8caa093cd3bfe157edf1f8` |
| `python-calibration-within.log` | `fbc2688db142e2c418e0aeac2303ac516cbbe6953fbb763ca6cb1a4284fee1b6` |
| `python-datasets-study.txt` | `9ee51534f267821c0cf810b6deb7cdf95ba7f742a411cfc1a8eeaba3f4b6586e` |
| `python-datasets-validity.txt` | `a931d2ed2328f53c0d5462535632cb18a088f7181818962eebb283b672b487d6` |
| `python-euclid.log` | `eb69f7c04c093f4c7cbc11522638cd308e16756a3cb60aa2371a1edce483c9f6` |
| `python-math.log` | `cbe7a337f15e8450dce64469f9071553628c06a17516f6782dfa3fe249dae768` |
| `python-ranking-current.log` | `fc86f54f7ea68a16c32af1888ab62a686a940fe2b4036eaebcb4ad2fc0781c80` |
| `python-ranking-planted.log` | `c1a621ac9a900a597382c4357706a7e23d2c2484fe8ff9a0edc572d6283469de` |
| `python-reference_song-current.log` | `45501f54af75fe3c124bd2be3a7fe22ffa0ef46795ef381e9e3a627c892b566c` |
| `python-reference_song-planted.log` | `2ddbee7ebf2cf0752e60be304285512fa198fd96f155ec9956c26a46908050b0` |
| `python-song_fit-current.log` | `19813a69b8d6338105f0aa1f0d11d1beed1c395d530224c9cb643500b68873da` |
| `python-song_fit-planted.log` | `efa31c2645b445bd1cf48b25d0db6fc515656055be777f14d6a9f60eb4c47723` |
| `python-study-current.log` | `71d0ec88d32b1d57d20ed5f010eb3b636675b94d5be4dc719faf85ee8e7e7f7d` |
| `python-study-planted.log` | `034db9169ddc16b74b0a0671d787fa7a08f050434d0f2fc8e2c43dbd2612dd53` |
| `python-validity-current.log` | `bd1f7daf489840e8187f8cc3980c19d14aaaea5ad4cdd7e8a0140239b3861343` |
| `python-validity-planted.log` | `d52703b3dedc74d9e7369d5659400689221a7b0f03910262bb4571a32306d097` |
| `python-xoshiro.log` | `6f80460bdf4baa4f53a1de3d9d0286804abb8a6995f1591ef278ada070621043` |

Lead note (merge): home paths in the eight cpp-/python- calibration, reference_song and song_fit logs were redacted to %USERPROFILE% at merge; the sha256 values above were updated to match.
