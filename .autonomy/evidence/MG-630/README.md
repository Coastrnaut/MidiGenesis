# MG-630 evidence: cross-track album metrics

Branch `feat/mg-630-album-metrics` (cut from `feat/mg-629-album-layer`). Spec:
`specs/630-mg-630-cross-track-album-metrics/`. All values are guards or descriptors, not quality scores. Nothing here
contacted a model or a network service; no listening was performed.

## Files
- Post-merge runs (main merged, MG-629 included): Release 109/109 (targeted album and ws CLI tests, test_metric_registry,
  governance.*, docs.*); core-only Release 2/2. Before the merge, 4 governance negative fixtures failed on the
  MG-629 base; main's governance fixture fix resolved them.
- `red-phase.log` - `core.album_metrics` and `workspace.album_cli` failing against the stub (no implementation, no CLI verb).
- `release-tests.log` - Release: core.album, core.album_metrics, test_ws_cli, workspace.ws_cli_process,
  workspace.album_cli, governance.*, docs.*.
- `core-configure.log`, `core-release-tests.log` - Qt-free core build (Release) and core.album / core.album_metrics.

## Acceptance mapping
| Acceptance | Proof |
|---|---|
| An album motif reused in at least 2 tracks of a fixture EP is detected | `core.album_metrics` checkFixtureEp: BEACON recurring in 3 tracks, TIDE in 4; `workspace.album_cli` asserts the same through `midigenesis_ws album metrics --json` |
| Transposed or inverted reuse | BEACON inversion hits in ignition (INVERT E5) and squall-line (INVERT E5 + TRANSPOSE -7); BEACON prime +5 augmented in first-light; TIDE -3 in long-watch |
| Curves match hand-computed values | checkFixtureEp (plan energy, tempo) and checkCurves (synthetic energy, density, tempo; flat/absent steps) |

## Hand-computed vs measured (fixture EP, album.json order)
| curve | hand-computed | measured |
|---|---|---|
| plan energy | 31/60 = 0.516667, 74.8/96 = 0.779167, 78.8/96 = 0.820833, 31.6/68 = 0.464706 | equal to 1e-6 |
| plan energy differences / directions | +0.2625, +0.041667, -0.356127 / "uud", peak 2, trough 3 (0-based), range 0.356127, 1 change | equal |
| tempo | 84, 124, 116, 92; +40, -8, -24; "udd"; range 40; 1 change | equal |
| synthetic combined energy | (0.6 + 2/32 + 80/127)/3 = 0.430807; (0.8 + 4/32 + 100/127)/3 = 0.570801; planned 0.82 | equal to 1e-9 |
| synthetic density | 2.0, 4.0, absent; "u?"; range 2 | equal |
| CLI (sequenced order) | tempo 116, 92, 124, 84 "dud" | equal |

Measured density of the fixture EP (notes per second, compiled with seed 1): 11.241, 22.421, 22.626, 12.847; combined
energy 0.4652, 0.7101, 0.7276, 0.4444 (MG-629 readings carried unchanged into the curves).

## Motif hits on the fixture EP (Release run)
| motif | first-light | squall-line | ignition | long-watch |
|---|---|---|---|---|
| BEACON | 3 prime (scaled) | 8 inversion (exact) | 12 prime + 2 inversion (exact) | 0 |
| TIDE | 2 prime | 2 prime | 13 prime | 7 prime (6 exact, 1 scaled) |

These counts equal the P0 research prototype's counts in `docs/lab/ep-pilot/REPORT.md` (album checks table), which
used the same interval-sequence method in Python.

Synthetic search oracle (hand-counted): prime +7 exact, inversion +16 scaled, retrograde +2 free (on a chordal pad,
top-note reduction), retrograde inversion +9 exact with MG-615 tag HOOK, 2 hits for a looped prime, 0 on a
non-matching line, drum role and channel 10 tracks excluded: 6 hits.

## Limitations
- Chromatic interval matching only: diatonic/tonal answers, ornamented, fragmented or octave-displaced restatements
  are not found. Rhythm is labelled, never required.
- Evidence is one 4-track EP (research P0); no primary study of cross-track motif recurrence was found.
- Timing: the fixture EP measured in about 0.001 s on the build host under normal build load.
