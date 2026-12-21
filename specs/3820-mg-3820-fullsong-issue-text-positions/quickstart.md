# Quickstart

From the repository root, after `cmake --preset windows-msvc-ninja` and a Release build of `mg_qt_tests` and `mg_core_tests`:

```text
ctest --preset agent-ninja-release -R "^fullsong\.issue_text_" 
ctest --preset agent-ninja-release -R "^core\.full_song_standalone$"
```

| Test | Shows |
|---|---|
| `fullsong.issue_text_positions` | both arms are sent the same lines with the right positions |
| `fullsong.issue_text_positions_limits` | counts, left-out parts, sort and cut first, no guess |
| `fullsong.issue_text_hash` | both hashes in the record, old pin refused |

Planted faults (each applied alone, built, run, reverted; recorded in `evidence/planted.md`): suffix missing; entry, section,
bar or beat off by one; a position guessed for an issue without one; the old hash written for the new text.
