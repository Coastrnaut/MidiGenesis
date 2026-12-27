# Similarity representations (MG-743, R6-219)

What this is: the checks of the three near-duplicate representations of the shared detector library.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the tests are listed below.

Checks of the three near-duplicate representations of the shared detector library
(`include/midigenesis/analysis/similarity_representations.h`, version `mg-743/1`; contract
`specs/743-mg-743-near-duplicate-representations-in-the-shared-det/contracts/similarity-representations.md`).

| Test | Program | Proves |
|---|---|---|
| `core.r6_simrepr_invariance` | `simrepr_invariance_check.cpp` | R6-018 transposed, re-rhythmed (L4), re-voiced (inner_voice) and augmented copies on the 24 frozen R6-004 songs reach resemblance 1.0 in each invariant representation and below 1.0 where the contract says; inner-voice copies are contained in the all-voices set of their host window (top-voice containment printed for contrast); interval and contour at n 6 and 3, onset at 2 bars; at least 10 known comparisons per cell |
| `core.r6_simrepr_containment` | `simrepr_containment_check.cpp` | a section transplanted into a longer host (seeded original material) has containment 1.0 in the host and, in `interval`, the host's containment in it equals its share within one n-gram (contour: below 1.0, its three-symbol n-grams repeat); section-level resemblance 1.0; diagnostics |
| `core.r6_simrepr_deterministic` | `simrepr_deterministic_check.cpp` | byte-identical reports equal to `golden/simrepr-songs.json`; the MG-270 batch diversity report equals `golden/diversity-mg270.json` (unchanged) |
| `backlog.r8_428.ac04` | `mg2701_near_dup_check.cpp` | MG-2701: how often each representation flags a transposed (+5), retimed (x 3/2), shuffled (4-bar blocks, seed 2701) or altered (every fourth top-line note +2) version of the 24 songs, each written as MGL and read back; `copies.tsv` lists them with the SHA-256 of their notes |
| `backlog.r8_428.ac07_interval`, `_contour`, `_onset` | `mg2701_near_dup_check.cpp` | one golden per representation (`golden/simrepr-interval.json`, `-contour.json`, `-onset.json`), so a change to one names it; each equals its rows of `simrepr-songs.json` |

Fixtures: `tests/fixtures/r6/main/songs/main-NN.mgl` (compile seed 20261203) and `tests/r6/transforms/labels/`.
Goldens hold only set sizes and ratios (no hashes). Regenerate `simrepr-songs.json` only on an intended change that
bumps the version: `mg_core_tests simrepr_deterministic_check tests/fixtures tests/r6/autonomy/similarity_repr --write`
(the MG-270 golden is never rewritten by `--write` once it exists).
Regenerate the three single goldens and `copies.tsv`, also only on an intended change:
`mg_core_tests mg2701_near_dup_check --write-goldens tests/fixtures tests/r6/autonomy/similarity_repr`.
