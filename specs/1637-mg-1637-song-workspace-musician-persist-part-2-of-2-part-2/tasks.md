# Tasks: Reference licence declarations saved and exported with the song (MG-1637)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reference-command.md, quickstart.md

## Phase 1: Setup

- [X] T001 Register `licence_declaration_check` (tests/core_standalone/licence_declaration_check.cpp) in tests/workspace/CMakeLists.txt as `backlog.cap_0229.ac02_licence_declaration_persisted` (PASS_REGULAR_EXPRESSION "licence_declaration_check: OK") and `cli.ws_reference_usage` (midigenesis_ws reference DIR --add with no --base, usage message) in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Add the record in include/midigenesis/core/reference_licence.h and src/core/reference_licence.cpp: `LicenceDeclaration {reference, licence, declaredBy, url, date}`, key `reference_licences`, limit 64; `validateLicenceDeclaration` ("reference 1..200 bytes, licence 1..300, declared_by 1..100, no control characters; url http:// or https:// + host, at most 2000 bytes, no spaces; date YYYY-MM-DD, a real calendar date"; error `ws.licence.field` naming the field); `licenceDeclarationsOf(const Composition&)` (absent = empty; damaged = `ws.licence.unreadable`); `withLicenceDeclaration(Composition, decl)` (`ws.licence.full` at 64); JSON of one and of the list

## Phase 3: User Story 1 - record and keep (P1)

- [X] T003 [US1] Add `declareReferenceLicence(WorkspaceService&, branch, baseToken, decl, const Actor&)` in include/midigenesis/workspace/reference_licence.h and src/workspace/reference_licence.cpp: refuse agents (`ws.licence.not_permitted`), read the branch, build the next envelope with only the metadata changed (plan state, locks and notes kept), commit as manual_edit with reason "declare reference licence" and the given base token (stale refused by the service)
- [X] T004 [US1] List the declarations in the bundle manifest as `referenceLicences` only when the song has some, in src/export/package.cpp
- [X] T005 [US1] Add `midigenesis_ws reference DIR [--branch B] [--add --reference --licence --declared-by --url --date --base TOKEN] [--json]` per contracts/reference-command.md in src/cli_ws/ws_cli.cpp, with the usage line and the docs/cli/README.md row
- [X] T006 [US1] Write tests/core_standalone/licence_declaration_check.cpp: two declarations recorded and read back from the newest version in order; .mgproj save/load keeps them; composition JSON round trip keeps them; bundle manifest lists them; a later note edit keeps them; a song without declarations has no manifest entry and no metadata key

## Phase 4: User Story 2 - only valid declarations by the person (P2)

- [X] T007 [US2] Extend licence_declaration_check: each invalid field (empty, too long, control character, ftp address, address with space, 2026-02-30, 2026-13-01, non-leap 2025-02-29) refused with `ws.licence.field`; stale base refused; agent refused; 65th refused with `ws.licence.full`; damaged stored value read as `ws.licence.unreadable`; the version count is unchanged after every refusal; a locked song accepts a declaration with locks and plan state unchanged

## Phase 5: Polish

- [X] T008 Build mg_core_tests and midigenesis_ws through the build token and run the quickstart regex; tick tasks

## Dependencies

T002 before T003-T005; T003-T005 before T006-T007; T008 last. T004 and T005 touch different files [parallel after T003].
