# MG-843 (R6-267) parity record: Python oracle vs C++ oracle, before deletion

Revision of the compared tree: `91033c7a7` (branch feat/mg-843-oracles-part1, main 274242a9 merged).
Product data source for both: `build/windows-msvc/Release/mg_core_tests.exe metric_tool` (Release, this slot).
Python: `python -I tests/oracles/metric_family_oracle.py <mg_core_tests> --program metric_tool` (the registration of
`oracle.metric_families` before this feature). C++: `mg_oracle_metric_family check <work>` after the driver
`tests/oracles/metric_family/MetricFamilyOracle.cmake` ran the 31 product steps (`plan.txt`).
Planted defects: Python receives them through a scratch wrapper tool (not committed) that runs the real metric_tool and
changes one dumped metric (raw + delta, or unknown flipped, or empty output); C++ receives the same plant with
`check --perturb <fixture>:<metric>:<delta>` / `--flip-unknown <fixture>:<metric>`, or a work folder without the dump.

## Verdicts

| Case | Python exit | Python result | C++ exit | C++ result | Same defect lines |
|------|-------------|---------------|----------|------------|-------------------|
| current tree | 0 | 894 values over 7 fixtures, 0 mismatches | 0 | 894 values over 7 fixtures, 0 mismatches | yes (no defect lines; logs byte-identical) |
| c_major_song pitch.range_semitones +1e-6 (beyond tolerance) | 1 | 1 mismatch: `c_major_song: pitch.range_semitones oracle=47.0 C++={... 'raw': 47.000001 ...}` | 1 | same line, 1 mismatch | yes (logs byte-identical) |
| c_major_song pitch.range_semitones +1e-12 (within tolerance) | 0 | 0 mismatches | 0 | 0 mismatches | yes (logs byte-identical) |
| c_major_song pitch.range_semitones unknown flipped | 1 | 1 mismatch: `... 'unknown': True ...` | 1 | same line, 1 mismatch | yes (logs byte-identical) |
| missing / unreadable c_major_song dump | 1 | JSONDecodeError traceback (no pass) | 2 | `cannot read .../dump/c_major_song.json` (no pass) | both fail; message form differs by design (C++ names the file, exit 2 per contract) |

Per-family sweep (reference_trance, one known metric of each of the 12 note/audio families raised by 1e-6): Python and
C++ both exit 1 with exactly 1 mismatch naming the same case and metric, every time. 8 of 12 logs are byte-identical;
in 4 (tension.pc_dispersion, rhythm.onset_entropy, form.self_similarity_mean, expressive.velocity_contour_correlation)
only the printed oracle value differs in the 15th-17th significant digit (largest difference 4.6e-15, summation order),
far below the 1e-9 tolerance.

Conclusion: on the current tree both oracles check the same 894 values over the same 7 fixtures with 0 mismatches
(each within 1e-9 of the same product values, so within 2e-9 of each other), and every planted case gives the same
verdict. Recorded count in `tests/oracles/metric_family/parity-baseline.json` (checked 894, fixtures 7), enforced
by governance.r6_oracle_metric_family_parity. The Python file is deleted in the commit that switches
`oracle.metric_families` to the C++ driver.

## Logs (sha256)

| File | sha256 |
|------|--------|
| `cpp-beyond.log` | `4dc62a3cb40c73fd315f4838f970bf295a68918893892588f7683813a9c66c20` |
| `cpp-current.log` | `56f5940f5eecdab0e3fd347972154b485f7f3c9ffd0d0096b2dd516805c3a8de` |
| `cpp-flip.log` | `6ed001004b18885295272947bb56b6dd62cf207f4692df1c31360925289325b7` |
| `cpp-missing.log` | `bec12e22b10ff33814d6fb890e01114bb8115d92be6eeae218a65f447d869880` |
| `cpp-within.log` | `56f5940f5eecdab0e3fd347972154b485f7f3c9ffd0d0096b2dd516805c3a8de` |
| `python-beyond.log` | `4dc62a3cb40c73fd315f4838f970bf295a68918893892588f7683813a9c66c20` |
| `python-current.log` | `56f5940f5eecdab0e3fd347972154b485f7f3c9ffd0d0096b2dd516805c3a8de` |
| `python-flip.log` | `6ed001004b18885295272947bb56b6dd62cf207f4692df1c31360925289325b7` |
| `python-missing.log` | `d19bf2a2bb50051e2dc0f73efa3ca6fd4f70db33ae5f31635abb92116f3c643d` |
| `python-within.log` | `56f5940f5eecdab0e3fd347972154b485f7f3c9ffd0d0096b2dd516805c3a8de` |
| `sweep/cpp-audio.rms_dbfs.log` | `ad6fc4d7462958c53569b2a72c8e469337021916339ac6d21aabb21be3b7a6ae` |
| `sweep/cpp-development.motif_edit_distance.log` | `aaa742f0e5654aa9e12005fb765ff3bb86e7b33c1302afb99cd36e1fab7956bf` |
| `sweep/cpp-expressive.velocity_contour_correlation.log` | `50c4c772016a0e91606e73444fa77bf4bcbf8b71e41a99143da112d8bbcceb83` |
| `sweep/cpp-form.self_similarity_mean.log` | `224e02a07fbb6192dc9780965b61cf580194d173fd9ad92e9291ffda0d4450e9` |
| `sweep/cpp-groove.kick_bass_alignment.log` | `10cb3805ef1f3c89521253b5aff7312da3f9f45e02e0f96e487b8d67587f36b6` |
| `sweep/cpp-harmony.chord_tone_duration.log` | `8a98e5d2aa15f6af7fa91edaf039a86c2ec436d35717dcbd91c1b8467eadc396` |
| `sweep/cpp-interval.mean_abs.log` | `8547bf92de275e46e608121fb70e75b8b8100f006d568eaf7115234bc3088bff` |
| `sweep/cpp-pitch.range_semitones.log` | `68c24c6ff4fb14233ba6d79a661c9adf4ef3340d9957a39c871c1679d6babda6` |
| `sweep/cpp-rhythm.onset_entropy.log` | `b3938cfd38987e33294096108e9068a52e232bd6a6d9f87269249714e8307953` |
| `sweep/cpp-tension.pc_dispersion.log` | `3d4db95440eb567989a5009c635937ee6c8f31e28cf19cd26e58599c96e6e3a0` |
| `sweep/cpp-texture.polyphony_mean.log` | `94da54d23763eae7ed0e26a0268a8df66d51bffaabf5da04bb50dec24ce05aa2` |
| `sweep/cpp-voice.assignment_cost.log` | `f1bab4aa5dbff5f4fa43943f95c42f4d2c9149517da69ac05bb3f7f0abd97d25` |
| `sweep/python-audio.rms_dbfs.log` | `ad6fc4d7462958c53569b2a72c8e469337021916339ac6d21aabb21be3b7a6ae` |
| `sweep/python-development.motif_edit_distance.log` | `aaa742f0e5654aa9e12005fb765ff3bb86e7b33c1302afb99cd36e1fab7956bf` |
| `sweep/python-expressive.velocity_contour_correlation.log` | `786638665d255c8df82a585054f049d7475b0e308cf90e72e073b9c7923529f2` |
| `sweep/python-form.self_similarity_mean.log` | `ba338f3df4a9ea52b36436a25ffa0ec76a47e69b9ac2e5f137c314b38f861bca` |
| `sweep/python-groove.kick_bass_alignment.log` | `10cb3805ef1f3c89521253b5aff7312da3f9f45e02e0f96e487b8d67587f36b6` |
| `sweep/python-harmony.chord_tone_duration.log` | `8a98e5d2aa15f6af7fa91edaf039a86c2ec436d35717dcbd91c1b8467eadc396` |
| `sweep/python-interval.mean_abs.log` | `8547bf92de275e46e608121fb70e75b8b8100f006d568eaf7115234bc3088bff` |
| `sweep/python-pitch.range_semitones.log` | `68c24c6ff4fb14233ba6d79a661c9adf4ef3340d9957a39c871c1679d6babda6` |
| `sweep/python-rhythm.onset_entropy.log` | `113707856316c517db87f672c7379c1b5fc174326ce9bd42481c3c3c444f8012` |
| `sweep/python-tension.pc_dispersion.log` | `ed7a6e68ad852c885932d8791e6c1cecec2454e78c67c75598fce21df4307890` |
| `sweep/python-texture.polyphony_mean.log` | `94da54d23763eae7ed0e26a0268a8df66d51bffaabf5da04bb50dec24ce05aa2` |
| `sweep/python-voice.assignment_cost.log` | `f1bab4aa5dbff5f4fa43943f95c42f4d2c9149517da69ac05bb3f7f0abd97d25` |
