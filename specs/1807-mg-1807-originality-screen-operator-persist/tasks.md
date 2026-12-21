# Tasks: Copy-only private backup with listed exclusions (MG-1807)

**Input**: specs/1807-mg-1807-originality-screen-operator-persist/ (plan.md, spec.md, data-model.md, contracts/backup.md)

**Tests**: requested by the AC ("Tests use stand-ins").

## Phase 1: Setup

- [X] T001 Add backup.cpp to mg_evidence_lib in tools/evidence/CMakeLists.txt and declare `Command backupCommand();  // MG-1807` in tools/evidence/commands.h, registered in tools/evidence/commands.cpp

## Phase 2: Foundational

(none)

## Phase 3: User Story 1 - persist working files without losing or leaking anything (P1)

**Independent Test**: `ctest -R "^backlog\.cap_0310\.ac01_"` prints `backup check: OK`.

- [X] T002 [US1] Implement tools/evidence/backup.cpp: options `--from`, `--to`, `--max-mb` (1..90, default 90 = 94,371,840 bytes), `--dry-run`; refusals `evidence.backup.no_source`, `evidence.backup.no_destination`, `evidence.backup.same_or_nested`, `evidence.backup.sealed_source` (exit 7), usage (exit 2)
- [X] T003 [US1] Manual walk in tools/evidence/backup.cpp: folder rules before entering (name contains "holdout" -> sealed; .ssh/.gnupg/keys/secrets/credentials -> key_path; .git -> vcs; case ignored); file rules in order not_regular, key_or_token (spec FR-003 list), over_size_limit (bytes listed)
- [X] T004 [US1] Copy rule in tools/evidence/backup.cpp: missing target -> copy to `<target>.mgbackup.tmp` then a hard link or a copy without overwrite, which fail if the target exists; existing target -> sha256 compare (unchanged | conflict); failed copy removes only its temporary file and ends with `evidence.backup.copy_failed` (exit 3) after the walk; dry run writes nothing
- [X] T005 [US1] Result (schema mg.evidence.backup/1, data-model.md) with sorted lists and the owner_step sentence; text output one line per entry plus summary and owner-step line
- [X] T006 [US1] Planted test tests/evidence/backup/backup.cmake: source with ordinary files (nested), stand-ins planted.key, id_rsa, .env, api-token.txt, MySecret.json, a 2 MB file with --max-mb 1, a stand-in-holdout/ folder, a keys/ folder, a .git/ folder; destination with an extra file, an identical file and a differing file; assert lists, reasons, untouched destination files, no files from excluded folders anywhere in the output, dry run writes nothing, refusals for nested destination and sealed source
- [X] T007 [US1] Register `backlog.cap_0310.ac01_backup_copy_only_listed_exclusions` in tests/evidence/CMakeLists.txt (LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION `backup check: OK`)

## Phase 4: Polish

- [X] T008 Add the dropped-list row in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the test is registered in the core build
- [X] T009 Regenerate the interface index (tests/resources/generated/reference/interfaces/interface-index.json) if mg_evidence commands are indexed; check mode prints 0 defects
- [X] T010 Build mg_evidence and run the test plus `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 (same file); T006/T007 after T005; T008-T010 last.

## Phase 5: Convergence

- [X] T011 List the files already copied (and the counts) in the copy_failed error of tools/evidence/backup.cpp, with a planted partial failure in tests/evidence/backup/backup.cmake per Edge Cases: copy that fails part way (contradicts)
