# Quickstart

```powershell
ctest --preset agent-ninja-release -R "^backlog.cap_0550.ac01"
```

Expected: `whole_song_recheck: OK`, with three "planted log rejected" lines. By hand: `studio auto run` with one of the case
files as `--mock-script`, then `studio auto log`.
