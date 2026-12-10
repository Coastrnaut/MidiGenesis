# Contract: song from source (MG-1066)

| Function | Result | Errors / findings |
|---|---|---|
| `songFromSource(SongFromSourceRequest, SongFromSourceReport*)` | Composition | song_from_source.bad_source, .no_harmony, .bar_mismatch, .bad_sections, preset lookup error |
| `repeatOnly(source, sections)` | Composition (source tiled, same sections) | — |
| `diagnoseArrangement(song, request)` | vector of Finding | arrangement.truncated, .repeat_only, .role_missing, .role_unexpected, .protected_changed, .transition_scope |
| `compareArms(request)` | ArmComparison (3 arms, uncertainty) | as songFromSource / composeSong |
| `roleLane`, `roleSectionInput`, `scaleSectionVelocity` (song.h) | shared runner steps | — |
