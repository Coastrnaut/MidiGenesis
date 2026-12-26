# Converge: MG-1310 (group 19, 2026-12-24)

- Date: 2026-12-24 (EST). Commit d32d585a9e on feat/group-19-studio-window (test only, no product change, FR-006).
  Logs: C:/GIT/MidiGenesis-tmp/group-logs/g19/t5.log (green); plant and red log in C:/GIT/MidiGenesis-tmp/spec-handover/
  (planted-1310-only-hidden.patch, red-g19-roundA.log: "mg1310_erase_bytes: FAIL 5").
- Outcome: DONE. No visible text changed, no golden change.

| FR / SC | Entry point (file:line) | Test (labels) |
|---|---|---|
| FR-001, FR-002, SC-001 no copy left after delete and close | src/gui/prompt_history_panel.cpp:123 (Delete words) > src/composer/prompt_history.cpp:121 erasePrompt > src/workspace_qt/sqlite_store.cpp:1682 (zero overwrite, then clear) | backlog.cap_0024.ac01_erased_words_absent_db_wal |
| FR-003, SC-002 other requests keep their words | prompt_history.cpp (reuse) | same test |
| FR-004 cancelled confirmation keeps the words | prompt_history_panel.cpp (confirmation) | same test |
| FR-005, SC-003 planted hide-only delete fails | sqlite_store.cpp:1682 | planted-1310-only-hidden (red) |
| SC-004 no-draft request: 0 copies | same chain | same test |
| FR-006, FR-007 no product change; temporary folders only | — | same test |

Acceptance (research template):

```
PATH      window: the history panel's "Delete words" on request A, confirmed, then the song closed (offscreen)
INPUT     a temporary song with requests A and B (distinct marker words), one with a draft copy of A
SEES      the panel's delete notice; A's row shows no words afterwards
STORED    A's history row empty and marked erased; the database and its log hold A only where a draft holds it; B intact
KILL      the files are read after the song is closed (no process kill: the check is the bytes on disk after close)
NOT       a cancelled delete leaves A; planted-1310-only-hidden (the text kept, only marked erased) fails the byte count
TEST      backlog.cap_0024.ac01_erased_words_absent_db_wal (gate tier)
```

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, FR-002, FR-003, FR-004, SC-001, SC-002, SC-004 | prompt_history_panel.cpp > prompt_history.cpp > sqlite_store.cpp | backlog.cap_0024.ac01_erased_words_absent_db_wal (t4.log:5) |
