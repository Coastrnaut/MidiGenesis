# Tasks: Song factory delivery (MG-3658)

- [ ] T001 [US1] `DeliverOptions`, `deliverSong`, `cleanName` in include/midigenesis/orchestration/factory_post.h
- [ ] T002 [US1] Delivery: precondition, naming, files, delivery.json, the MG-3659 `state delivered` event, `--prompt` pinned copy in src/orchestration/factory_post.cpp (FR-001, FR-002, FR-005, FR-006)
- [ ] T003 [US2] Versions, unchanged, foreign folder in src/orchestration/factory_post.cpp (FR-003, FR-004)
- [ ] T004 [US3] Index row append and print store in src/orchestration/factory_post.cpp (FR-007, FR-008)
- [ ] T009 Run folder only (owner decision 208): `--run DIR` required; `factory.deliver.outside_run`, `factory.deliver.out_repo` in src/orchestration/factory_post.cpp (FR-011)
- [ ] T005 `factory deliver` in src/cli/factory_post_cli.cpp (contract)
- [ ] T006 CLI test tests/cli/factory_deliver.cmake registered in tests/cli/CMakeLists.txt (held, mismatch, foreign, unchanged, version 2, CRLF index with BOM, duplicate path, prints duplicate, prompt not pinned, outside the run folder, MidiGenesis-out)
- [ ] T007 Document `factory deliver` in docs/cli/README.md
- [ ] T008 Build Release; run `^cli\.factory_(post|deliver)$` and the analysis factory tests
