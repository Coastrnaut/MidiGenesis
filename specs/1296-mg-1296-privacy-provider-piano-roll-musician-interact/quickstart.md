# Quickstart: MG-1296

Build `mg_core_tests` (agent-ninja-release), then:

```
ctest --preset agent-ninja-release -R "backlog\.cap_0010\." --timeout 900
```

Expected: three tests pass; the output prints one line per scene (song160, notes100k, notes1m) with cold, p50, p95,
max, frames and "33 ms: met|missed", 0 mismatches, and the plant lines (density hits and LOD grid fail on mismatches;
deferred plant p95 >= 40 ms, missed).

## Result (2026-12-19, slot-7, Release, agent-ninja preset)

| Test | Result | Time |
|------|--------|------|
| backlog.cap_0010.ac01_whole_song_zoom_hits | Passed | 0.60 s |
| backlog.cap_0010.ac02_stress_scene_p95 | Passed | 2.50 s |
| backlog.cap_0010.ac03_forced_raster_click_identity | Passed | 1.71 s |

ac02 rows: notes100k p95 23.44 ms (33 ms met, not enforced), notes1m p95 234.60 ms (missed, not enforced, 5 warm
frames), deferred plant p95 47.55 ms (missed); 0 click mismatches on every product row; the density, deferred and LOD
plants are detected.
