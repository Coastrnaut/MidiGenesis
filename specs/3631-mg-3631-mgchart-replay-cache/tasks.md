# MG-3631 tasks

- [x] T001 Define the replay key (comparison and MIDI-only layers), the entry record and the lookup outcome (src/workspace/replay_cache.cpp).
- [x] T002 [US1] Lookup with field-by-field key equality and entry digest; store with immutability, failed and partial records and the failed folder; `CachingExecutor` for the controller.
- [x] T003 [US3] Quarantine damaged and mismatching entries with a reason; refuse incomplete keys.
- [x] T004 [US1][US2][US4] `core.replay_cache`: cold, warm, resumed; each key field; F14 cases; 001; failed write.
