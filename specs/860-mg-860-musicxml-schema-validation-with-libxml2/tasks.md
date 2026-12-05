# Tasks: MusicXML schema validation with libxml2 (MG-860, R6-285)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validator-cli.md, quickstart.md
**Named tests**: `export.musicxml_xsd`, `mcp.export_musicxml_xsd`, `governance.r6_musicxml_xsd_skip_reason` (test-first).

## Phase 1: Setup

- [ ] T001 Build the slot (windows-msvc-release, -j 8 below normal) and run the old tests `export.musicxml_xsd`, `export.musicxml_xsd_dotnet`, `mcp.export_musicxml_xsd` to produce the current exports under build/windows-msvc/tests/ (baseline log in .autonomy/evidence/MG-860/)
- [ ] T002 Record `ctest --preset windows-msvc-release -N` test list before the change in .autonomy/evidence/MG-860/ctest-N-before.txt

## Phase 2: Foundational (fixtures)

- [ ] T003 [P] Create the original fixtures tests/fixtures/musicxml/valid/minimal.musicxml and tests/fixtures/musicxml/invalid/{unknown_element,wrong_root,malformed,remote_entity}.musicxml (verdicts: minimal exit 0 `VALID`; unknown_element exit 1 naming `not-a-musicxml-element`; others exit 1 `INVALID`)
- [ ] T004 Run the old validator (both engines) on the T001 exports and the T003 fixtures; run the host's `xmllint` (informational, same engine, catalog mapping the two imports, `--nonet`) on the same files; write the old verdicts into .autonomy/evidence/MG-860/parity.md (paths relative, no home paths)

## Phase 3: User Story 2 - missing libxml2 is a visible skip (P1)

**Goal**: skip path is a skip with reason, never a pass. **Independent test**: `governance.r6_musicxml_xsd_skip_reason`.

- [ ] T005 [US2] Write the guard tests/cmake/musicxml_xsd_skip_reason_check.cmake (checks 1-5 of plan §Guard, each with its planted negative) and register `governance.r6_musicxml_xsd_skip_reason` in tests/cli/CMakeLists.txt (PASS_REGULAR_EXPRESSION `r6_musicxml_xsd_skip_reason: OK`, TIMEOUT 300); pointer comment in tests/governance/CMakeLists.txt; configure and run it: it must FAIL before T006-T008 (drivers have no skip path, properties lack SKIP_RETURN_CODE, old script present) - log the red run
- [ ] T006 [US2] Add the skip block (`SKIP_REASON` -> print `<name>: SKIPPED: <reason>`, `cmake_language(EXIT 77)`) to tests/cmake/musicxml_xsd_test.cmake and tests/cmake/mcp_musicxml_xsd_test.cmake
- [ ] T007 [US2] tools/musicxml_xsd/CMakeLists.txt: `find_package(LibXml2 QUIET)`, MSVC/MinGW usability rule, global property `MG_MUSICXML_XSD_SKIP_REASON`, `message(STATUS ...)` of the outcome; add_subdirectory in tools/CMakeLists.txt
- [ ] T008 [US2] Register both schema tests with `-DVALIDATOR=$<TARGET_FILE:mg_musicxml_xsd>` or `-DSKIP_REASON=<reason>` and `SKIP_RETURN_CODE 77` in tests/cli/CMakeLists.txt and tests/mcp/CMakeLists.txt; remove `export.musicxml_xsd_dotnet`

## Phase 4: User Story 1 - valid accepted, invalid rejected with the element named (P1)

**Goal**: the libxml2 validator. **Independent test**: `export.musicxml_xsd`, `mcp.export_musicxml_xsd` on a host with libxml2; guard check 4.

- [ ] T009 [US1] Implement tools/musicxml_xsd/musicxml_xsd.cpp per contracts/validator-cli.md (exit 0/1/2; `VALID <file>` / `INVALID <file> line <N>: <message>[ (+K more)]`; mapped imports; refused schemed URLs; `XML_PARSE_NONET`, no DTD load; structured errors with the LIBXML_VERSION 2.12 signature switch); target `mg_musicxml_xsd` only when usable, MSVC `/wd4996`, DLL copy POST_BUILD
- [ ] T010 [US1] Switch the validation steps of tests/cmake/musicxml_xsd_test.cmake and tests/cmake/mcp_musicxml_xsd_test.cmake to `${VALIDATOR} --xsd <dir> <files>`, add the committed planted fixture as a second negative, require the element name in each rejection; drop `SCRIPT`/`ENGINE`

## Phase 5: User Story 3 - portable, old script gone, license recorded (P2)

- [ ] T011 [US3] Delete scripts/validate_musicxml.ps1 in the same commit as T008/T010; update tests/fixtures/musicxml/xsd-4.0/SOURCE.md usage line
- [ ] T012 [P] [US3] Add libxml2 to docs/licenses/dependencies.json `build_tools` (MIT, upstream source, scope not shipped, never downloaded) and a not-shipped development dependency paragraph to docs/licenses/THIRD_PARTY_NOTICES.md
- [ ] T013 [US3] Re-run the guard: green (log the green run)

## Phase 6: Polish and evidence

- [ ] T014 Complete .autonomy/evidence/MG-860/parity.md: new verdicts (skip path on this host), `_dotnet` retirement note, ctest -N before/after diff (only `export.musicxml_xsd_dotnet` removed, guard added)
- [ ] T015 Run `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` (governance.distribution, governance.sbom stay green)
- [ ] T016 Merge main (commit at once), configure, Release build; test-count check `ctest --preset windows-msvc-release -N -R "^(export\.musicxml_xsd|mcp\.export_musicxml_xsd|governance\.r6_musicxml_xsd_skip_reason)"` = 3; run the named tests; full Release ctest -j 8 below normal; core-release build/tests skipped (B6, gate covers)
- [ ] T017 Write evidence under .autonomy/evidence/MG-860/ (commands, exit codes, log sha256, revision); grep committed files for home paths
- [ ] T018 Checklist count 0 for every file in checklists/; final report (P9)

## Dependencies

T001-T002 -> T003-T004 -> US2 (T005 red -> T006-T008) -> US1 (T009-T010) -> US3 (T011-T013) -> Polish. T003 and T012 are on disjoint files [P].

## Implementation strategy

MVP = US2 (skip path is what this host runs) + US1 code; US3 lands in the switching commit.
