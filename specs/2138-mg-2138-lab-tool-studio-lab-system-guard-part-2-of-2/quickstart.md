# Quickstart

1. Build `mg_core_tests`.
2. `ctest --preset agent-ninja-release -R "^backlog\.cap_0512\."`: four tests pass.
3. `ctest --preset agent-ninja-release -R "^catalog\.(discovery_lab|lab_)|^backlog\.cap_0510b"` passes.

## Fail-check

Release build, 2026-12-21. The old behaviour was put back in all four places in one build; each test failed for its own reason. With the
code restored all four pass.

| Test | Put back | Failure |
|---|---|---|
| `ac01_resolve_ranked_item_unique_candidate` | no check for a second rank or candidate | "a candidate with two ranks is refused", "a rank with two candidates is refused" |
| `ac02_skip_duplicate_fingerprint_lab_candi` | every seed listed | "listed per seed: t-001 repeats t-000", "a planted duplicate per seed was not refused" |
| `ac03_warn_when_band_do_not_separate_candi` | no band warning | "no warning for a band that holds every candidate" |
| `ac04_warn_when_hypothesis_factor_not_vari` | no factor warning | "no warning for a factor with one value", "no warning for a factor that no strategy has" |

## Changed lab reports

Reports in tests/fixtures/lab/cycles, written again with `mg_core_tests lab_tool run <brief.json>`. They are records of lab
runs, not music, MIDI or profile goldens. Every kept row has its former values except the rank.

| Cycle | Rows before | Rows now | Other change |
|---|---|---|---|
| c01 | 63 | 63 | band warning |
| c02 | 26 | 21 | band warning |
| c03 | 40 | 38 | - |
| c04 | 48 | 30 | shortlist names -038 in place of -039 (the same notes) |
| c05 | 60 | 40 | band warning |
| c06 | 63 | 63 | none, file unchanged |
| c07 | 26 | 21 | - |
| c08 | 40 | 38 | shortlist names -026 in place of -027 (the same notes) |
