# Run record

2026-12-21, Windows x64, Release (windows-msvc-ninja), branch feat/g-task-runs.

| Test | Result |
|------|--------|
| `backlog.mg_2802.ac01_note_origin` | passed, 4 planted answers rejected |
| `backlog.mg_2802.ac02_held_note_at_the_edge` | passed |
| `backlog.mg_3048.*` and `core.selective_acceptance_standalone` (existing) | passed |

The first run of the edge test failed on a wrong expectation: with bars 2-3 selected both notes lie inside, so no note crosses an
edge and none is listed. The expectation was corrected; the contract did not change.
