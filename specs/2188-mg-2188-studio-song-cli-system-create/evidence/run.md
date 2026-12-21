# Run record

2026-12-21, Windows x64, Release (windows-msvc-ninja), branch feat/g-task-runs.

| Test | Result |
|------|--------|
| `backlog.cap_0550.ac01_re_check_whole_song_after_local_repa` | passed, 5.2 s |

- The product already ran the global checks again on the whole song; no product code was changed. The test proves it.
- The test also reads 3 planted logs (only the repaired span checked, no re-check step, a broken check called kept) and rejects
  all 3.
