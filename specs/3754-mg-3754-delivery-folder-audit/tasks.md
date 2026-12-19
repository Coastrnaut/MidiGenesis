# Tasks: Delivery-folder audit (MG-3754)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: requested (AC-1, AC-2).

## Phase 1: Setup

- [X] T001 Declare ManifestEntry, Finding, AuditResult, parseManifest and auditDelivery in include/midigenesis/export/delivery_audit.h

## Phase 2: Foundational

- [X] T002 Implement parseManifest in src/export/delivery_audit.cpp: tab-separated, `#` comments and blank lines ignored, `file<TAB>` header ignored; sha256 "64 lowercase hex digits"; programs "0..127 or - for none", same count as tracks; refuse `..`, absolute paths and duplicates with the line number

## Phase 3: User Story 1 - A complete folder passes (P1)

- [X] T003 [US1] Implement auditDelivery in src/export/delivery_audit.cpp: walk regular files recursively (relative `/` paths, sorted), hash listed files, read named tracks and first programs of listed files with TRACKS, skip the manifest when it is inside the folder
- [X] T004 [US1] Add the `delivery-audit DIR --manifest FILE [--json]` command in src/cli/main.cpp (option table, dispatch, usage line, holdout guard 7, exit 0/5/2/3) and the row in tests/cli/studio/audit/coverage-map.json

## Phase 4: User Story 2 - Each problem is named (P1)

- [X] T005 [US2] Output order missing, then sha_mismatch/tracks_mismatch/programs_mismatch in manifest order, then extra by path; text lines and JSON `mg.delivery.audit/1`, in src/export/delivery_audit.cpp and src/cli/main.cpp
- [X] T006 [US2] Write tests/cli/delivery_audit.cmake (complete folder passes; missing, changed and stray named; tracks/programs mismatch named; JSON stable; malformed manifest 2; missing folder 3) and register `cli.delivery_audit` in tests/cli/CMakeLists.txt

## Phase 5: Polish

- [X] T007 Reconfigure, build midigenesis, run cli.delivery_audit and the CLI coverage/audit tests

## Dependencies

T001 → T002 → T003 → T004/T005 → T006 → T007.
