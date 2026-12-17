# Tasks: Per-song listening notes (MG-3663)

- [ ] T001 [US1] `notesText` and the banned word list in include/midigenesis/orchestration/factory_post.h, src/orchestration/factory_notes.cpp (FR-001..FR-004)
- [ ] T002 [US2] `listen` event kind (person authors only) in src/orchestration/factory_post.cpp (FR-007)
- [ ] T003 [US1] Deliver writes notes.txt / "notes - version N.txt" in src/orchestration/factory_post.cpp (FR-005)
- [ ] T004 [US3] `factory notes SONGDIR [--out FILE]` in src/cli/factory_post_cli.cpp (FR-006)
- [ ] T005 Tests in tests/cli/factory_deliver.cmake: notes in the delivery record, byte-stable, banned words, listen event, tool listen refused, held header, --out inside the song refused
- [ ] T006 docs/cli/README.md
- [ ] T007 Build Release; run `^cli\.factory_(post|deliver)$`
