# Tasks: Typed kit experiment definitions (MG-1042)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (each FR/SC maps to a planted CTest case; plan "Test plan").
**Start condition**: implement only after MG-1022, MG-1023, MG-1024 and MG-1032 are merged into the branch
(pipelined rule); MG-1043 later supplies the real operation catalog.

## Phase 1: Setup

- [X] T001 Create tools/evidence/kit/ with kit.h (definition, arm, catalog, migration and successor types; the closed `evidence.kit.*` code set of FR-002) and register kit.h, definition.cpp, migrate.cpp and kit_commands.cpp as one block after MG-1110's audit block in tools/evidence/CMakeLists.txt (S9 order)
- [X] T002 Declare `std::vector<Command> kitCommands();` in tools/evidence/commands.h and append it in builtinCommands() in tools/evidence/commands.cpp (one line each)
- [X] T003 Create tests/evidence/kit/ with the driver kit.cmake (MODE parameter) and register `evidence.r8_kit_def_{valid,invalid,version,migrate,map,nodocs,scaffold}` (label evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION `r8_kit_def_<mode>: OK`) in one block in tests/evidence/CMakeLists.txt

## Phase 2: Foundational

- [X] T004 Implement the bounded strict reader in tools/evidence/kit/definition.cpp: file at most 1 MiB, depth at most 16, strict UTF-8 without BOM (`evidence.kit.encoding`), duplicate object keys refused (`evidence.kit.duplicate_key`), exact integers via MG-1024 helpers, simple ids via the MG-1032 check ("1-64 characters from a-z, 0-9, -, _, ., starting with a letter or digit, no .., / or \"), path-like ids `evidence.kit.path`; errors through the MG-1023 convention with the field path of the first fault in input order
- [X] T005 Implement the two catalog readers (`mg.kit.operations/1` id + version pairs unique; `mg.kit.brief_sets/1` id, version, 64-hex sha256) in tools/evidence/kit/definition.cpp
- [X] T006 Write dev fixtures tests/evidence/kit/catalogs/operations-dev.json (at least 3 operations) and tests/evidence/kit/catalogs/brief-sets-dev.json (2 sets)

## Phase 3: User Story 1 - Validate a comparison written as data (P1)

**Independent test**: `evidence.r8_kit_def_valid` and `evidence.r8_kit_def_invalid`.

- [X] T007 [US1] Implement the definition field table of data-model.md in tools/evidence/kit/definition.cpp: `question` "1-500 characters", every other string "1-256 characters" and `note` texts "at most 1000"; `seeds` "1..1024 items, each 0..4294967295, unique"; `arms` "2..16 items, ids unique", params "at most 32 simple-id keys to string, integer, boolean or list of those"; `checks` "0..64, unique"; `analysis.primary` one of `checks`; `design.unit` `brief|brief_seed`, `design.pairing` `brief_seed|brief|none`; `requested_mode` in the six-value set; `requested_budget_usd` "`0` or decimal with at most 6 decimals" and `0` in offline_development, mock, replay, dry_run (`evidence.kit.mode_budget`); unknown fields refused
- [X] T008 [US1] Implement `kit validate --describe` (`mg.kit.describe/1`, the field table), canonical output (sorted keys, compact, LF) and `definition_sha256`, cross-file duplicate definition ids, and `kit validate` (`mg.kit.validate/1` with the catalog sha256 values) in tools/evidence/kit/kit_commands.cpp
- [X] T009 [P] [US1] Write tests/evidence/kit/definitions/two-arm-dev.json and second-comparison-dev.json (data-only proof) and 14 planted invalid files under tests/evidence/kit/definitions/invalid/ named `<code>--<path>.json` (duplicate arm id, missing id, unknown field, seed as string, seed out of range, one arm, unknown operation version, unknown brief set, path-like brief-set id, mode/budget, money as number, duplicate key, BOM, nested params)
- [X] T010 [US1] Implement the valid and invalid MODEs in tests/evidence/kit/kit.cmake (two runs byte-identical; second definition validates with the same binary; each invalid file gives its code and path; nothing written)

## Phase 4: User Story 2 - Versions migrated explicitly or refused (P1)

**Independent test**: `evidence.r8_kit_def_version`, `evidence.r8_kit_def_migrate`.

- [X] T011 [US2] Implement the version rule (only `mg.kit.definition/1`; `/0`, `/2` → `evidence.kit.version_unknown` naming the supported version; missing → `missing_field`; drafts → `evidence.kit.draft`) in tools/evidence/kit/definition.cpp
- [X] T012 [US2] Implement `kit migrate` in tools/evidence/kit/migrate.cpp: read the explicit registry (refuse unreadable, non-JSON or no `entries` list), find the entry (`legacy_unknown`), write the draft with `draft: true` and the migration block in the fixed FR-009 field order and the data-model disposition table, atomically, refusing an existing `--out` (`evidence.kit.exists`)
- [X] T013 [P] [US2] Write tests/evidence/kit/legacy/registry-planted.json (two planted entries in the evidence_registry.json form) and goldens/e01-draft.json, goldens/e02-draft.json (hand-written)
- [X] T014 [US2] Implement the version and migrate MODEs in tests/evidence/kit/kit.cmake (3 wrong-version cases, no coercion, draft goldens, draft refused by validate, registry sha256 unchanged)

## Phase 5: User Story 3 - No docs read (P2)

**Independent test**: `evidence.r8_kit_def_nodocs`.

- [X] T015 [US3] Implement `--trace-opens FILE` for every kit command in tools/evidence/kit/kit_commands.cpp (canonical path per opened file, one per line; off by default)
- [X] T016 [US3] Add tools/evidence/kit/ to the MG-1022 docs-literal check's scanned-file list (one line in its list file) and add a planted kit source fixture with a `docs/` literal under tests/evidence/kit/planted/
- [X] T017 [US3] Implement the nodocs MODE in tests/evidence/kit/kit.cmake (trace equals the 3 named files with a decoy docs/ tree present; 3 path-like ids refused; the planted literal reported with file and line)

## Phase 6: User Story 4 - Successor mapping without equivalence claims (P2)

**Independent test**: `evidence.r8_kit_def_map`.

- [X] T018 [US4] Implement `kit map` in tools/evidence/kit/migrate.cpp: successor must validate; required `--differences` (`mg.kit.differences/1`, at least one row, else `differences_empty`); `equivalence` default `not_claimed`; `equivalent` only with `--signoff` (`equivalence_unsigned`); write `mg.kit.successor/1` atomically, refuse an existing `--out`
- [X] T019 [P] [US4] Write tests/evidence/kit/successor/e01-successor.json, e01-differences.json and goldens/e01-successor-record.json (hand-written)
- [X] T020 [US4] Implement the map MODE in tests/evidence/kit/kit.cmake (golden equal, unsigned claim refused, empty differences refused, unknown entry refused, registry sha256 equal before and after 4 runs)

## Phase 7: User Story 5 - Scaffold (P3)

**Independent test**: `evidence.r8_kit_def_scaffold`.

- [X] T021 [US5] Implement `kit scaffold` in tools/evidence/kit/kit_commands.cpp (first two catalog operations as arms A and B, first brief set, seed 1, offline_development, budget `0`; refuse fewer than two operations or no brief set with `evidence.kit.range`; refuse an existing `--out`)
- [X] T022 [US5] Implement the scaffold MODE in tests/evidence/kit/kit.cmake (output validates; exactly one file written; catalog-too-small refusal)

## Phase 8: Polish

- [X] T023 Write resources/kit/definition-1.schema.json, add its row to resources/MANIFEST.json (mode data, sha256 of the LF bytes) and add a parity case to the valid MODE that compares the document's fields, types and enumerations with `kit validate --describe` output (FR-016a)
- [X] T024 Add a pins-manifest rule for tests/evidence/kit/legacy/** (class input: planted entry_sha256 literals) in tests/fixtures/pins-manifest.json
- [X] T025 Build Release through the build token; run `^evidence\.r8_kit_def_`, `^(governance|docs)\.` and the evidence area through the test token (`-j 4 --timeout 900`); record results here
- [X] T026 Confirm Qt-free (`governance.r7_evidence_no_qt`) and that run.cpp, runall.cpp, runner_checks.cpp, freeze.cpp, build_record.cpp, experiments.cpp and the registry files are unchanged (git diff)

## Dependencies

Setup → Foundational → US1 → US2 (uses the reader) → US3, US4, US5 (any order; US4 uses `kit validate`).
External: MG-1022 (T016), MG-1023/1024/1032 (T004), MG-1043 (catalog producer, not blocking).

## Parallel examples

- T009, T013, T019 (fixtures) can be written together.
- After T008: US3 (T015-T017) and US5 (T021-T022) run in parallel with US2.

## Implementation strategy

MVP = US1 (validate). Then US2 (versions), then US3-US5. One commit per task group; build and targeted tests at the
end of each story.

## Implementation notes (2026-12-10)

- T001: kit.h is a header, so the CMake block lists the three .cpp files only.
- T003: the tests pass on exit status (governance.r6_test_honesty), not on PASS_REGULAR_EXPRESSION; the driver still
  prints `r8_kit_def_<mode>: OK`.
- T004: MG-1032 had no generic kit-id check, so `mg::ids::isSimpleName` and `mg::ids::hasPathSyntax` were added to
  the shared module (include/midigenesis/core/simple_id.h, src/core/simple_id.cpp) with a hand-written case table in
  tests/core/util/simple_id_check.cpp (no local copy in the kit, FR-017). Inputs are read with MG-1025's
  `mg::platform::readLimited` and written with `mg::platform::saveAtomic`; helper io errors map through MG-1023's
  `fromHelperError` (a missing file is `evidence.io.not_found`, exit 3). Parse-level faults (size, depth, BOM, UTF-8,
  duplicate key, integer range, syntax) name the path `$`. The version gate (draft, then schema) runs before the
  field walk; missing fields are reported when their object closes, so a later present field's fault comes first.
- T009: arm ids follow the simple-id grammar (lower case), so the planted duplicate is `a`/`a` and the scaffold arms
  are `a` and `b` (the plan's "A and B"). 15 invalid files; parse-level ones use `_root_` for `$` in the file name.
- T013: the drafts are written in the indent-2 sorted-key form (readable for the person who resolves them); the
  goldens were written from the FR-009 table independently of the binary.
- T016: open. MG-1022 (the docs-literal check) is not on this branch (held until after the paid window); until then
  the nodocs MODE runs a stand-in literal scan over tools/evidence/kit and the planted source
  tests/evidence/kit/planted/planted_docs_reader.cpp.txt (reported as file:line). When MG-1022 lands, add
  tools/evidence/kit/ to its scanned-file list and the planted file to its planted cases.
  Done 2026-12-12: MG-1022's check is on main. `mg_repo_check docs-reads` now also scans every .cpp, .h and .hpp file
  under tools/evidence/kit/ and its subfolders (35 files on db4cb7b6b, 0 literals), and an empty kit folder is exit 2.
  Its self-test puts planted_docs_reader.cpp.txt into the kit folder and into a new subfolder and requires both reports
  with file and line. The check is C++: it needs the lead's build and the two governance docs-reads tests to prove it.
- T023: the MANIFEST row uses a new kind `kit.schema` (mode data, consumer mg_evidence); cmake/MidiGenesisResources.cmake
  accepts it (one regex word and the comment).
- T024: pin rules also cover tests/evidence/kit/catalogs/*.json (planted brief-set sha256 values) and goldens/*.json.

- T025 (2026-12-10): Release build of mg_evidence and util_simple_id_check through the build token; through the test token:
  `evidence.r8_kit_` 16/16 (7 kit_def, 9 MG-1043 kit_ops), `^docs\.` 49/49, `simple_id` 1/1, `^governance\.` 345/350 on 0b5cab842
  with r6_pin_manifest then fixed by the pins regeneration (de6572c43; rerun 1/1) and the 4 known integ failures not
  from this branch (r6_evidence_build_record EBR-007, r8_dispositions, r8_spec_readers, r8_loc_census).
- T026 (2026-12-10): governance.r7_evidence_no_qt passed; `git diff 4ff7d68f7 HEAD` over run.cpp, runall.cpp,
  runner_checks.cpp, freeze.cpp, build_record.cpp, experiments.cpp and registry*.cpp is empty.
