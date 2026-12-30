# Quickstart: Restore works for every rejection

Prerequisites: a Release build of `mg_core_tests`, `mg_studio_tests` and `midigenesis_studio_core`.

1. Core: `ctest --preset agent-ninja-release -R "^core\.rejection_sources$"`. Expected: each of the 7 forms is rejected, refused, restored and promoted; damaged records; kills; 0 requests.
2. Window: `ctest --preset agent-ninja-release -R "^test_mg2900_restore_every_rejection$"`. Expected: reject in the composer session, restore in Candidate decisions, same row text and provenance; a rejection made while the song can't be written is stored by the next save.
3. Neighbours: `ctest --preset agent-ninja-release -R "rejected_stays|candidate_rejection|guided|approval_inbox|composer_session|candidate_decisions|storage_budget"`. Expected: all pass.

Details of the records: [contracts/rejection-records.md](contracts/rejection-records.md); rules of the order: [data-model.md](data-model.md).
