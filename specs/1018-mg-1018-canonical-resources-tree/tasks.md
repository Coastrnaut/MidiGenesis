---
description: "Task list for MG-1018 canonical resources tree, manifest and build embed"
---

# Tasks: Canonical resources tree, manifest and build embed (MG-1018)

**Input**: specs/1018-mg-1018-canonical-resources-tree/ (spec.md, plan.md, research.md, data-model.md,
contracts/resources-manifest.md, quickstart.md)
**Tests**: requested by the spec (SC-001..005, planted negatives, hand-entered digests).

## Phase 1: Setup

- [X] T001 Record the 18 Git blob SHA-256 values of docs/lab/engineering/rounds/round3/design/tokens.json, the 16 icons under docs/lab/engineering/rounds/round3/design/icons/ and docs/lab/engineering/rounds/round4/ux/ia-catalogue.json (from `git show HEAD:<path>`) as hand-entered constants in tests/resources/digests.cmake (the independent oracle; never read from the manifest)
- [X] T002 `git mv` the files to resources/design/tokens.json, resources/design/icons/*.svg and resources/ux/ia-catalogue.json (bytes unchanged)

## Phase 2: Foundational

- [X] T003 Write resources/MANIFEST.json: `"schema": "mg.resources.manifest/1"`, rows with `id` (format `[a-z0-9][a-z0-9-]*(\.[a-z0-9][a-z0-9-]*)*`), `path` (starts with `resources/`, forward slashes, no `..`, no drive or leading `/`), `schema_version` 1, `sha256` (64 lower-case hex over CRLF-folded bytes), `consumer` `mg_core`, `mode` `embed`, `kind` (`design.tokens`, `design.icon`, `ux.ia-catalogue`); icon rows `design.icon.<stem>` in sorted file-name order
- [X] T004 Write cmake/MidiGenesisResources.cmake: `mg_resources_validate` (collect every problem as `resources: row <n> (<id>): <reason>` or `resources: <reason>`, refusing missing file, digest mismatch, wrong schema, unknown schema_version, duplicate id, bad id, absolute path, traversal, unknown mode, unknown kind, unlisted `.svg` in an embedded icon folder), `mg_resources_write` (the three generated sources with the unchanged symbols of data-model.md), `mg_embed_resources(TARGET MANIFEST OUT)` (validate, then write, add sources, add configure dependencies) and script mode (`-DMANIFEST -DROOT -DOUT -P`)

## Phase 3: User Story 1 - one canonical tree (P1)

**Independent test**: governance.r8_resources_digests passes; core palette/icon/shell tests pass on the new paths.

- [X] T005 [US1] Replace the three embed blocks in src/CMakeLists.txt (lines 50-121) with `include(MidiGenesisResources)` and one `mg_embed_resources(TARGET mg_core MANIFEST ${PROJECT_SOURCE_DIR}/resources/MANIFEST.json OUT ${CMAKE_CURRENT_BINARY_DIR}/generated)`
- [X] T006 [P] [US1] Point the repository checks at the new paths: tools/repo_check/checks/artwork.cpp, design_tokens.cpp (tokens and icons from resources/design, design-system.md stays in docs), ia_catalogue.cpp, panel_reference.cpp, round3_guides.cpp, screenshot_inventory.cpp, studio_action_audit.cpp
- [X] T007 [P] [US1] Point the tests at the new paths: tests/pianoroll.cmake, tests/round4_workspace.cmake, tests/core_standalone/pianoroll_palette_check.cpp (message), tests/gui/test_levels.cpp, test_palette_catalogue.cpp, test_panel_help.cpp, test_review_hub.cpp, test_settings_window.cpp, tests/cli/studio/parity/parity_check.cpp
- [X] T008 [P] [US1] Update path comments in include/midigenesis/pianoroll/palette.h, include/midigenesis/shell/{ia_catalogue,icons,levels,review_hub,settings_catalog}.h, src/gui/{panels_tab,studio_pages,theme_palette}.h, src/shell/{layout,levels}.cpp
- [X] T009 [US1] Add tests/resources/digests.cmake and register `governance.r8_resources_digests` (18 hand-entered digests equal the CRLF-folded file digests; the generated sources hold the same bytes) in tests/resources/resources.cmake, included from tests/CMakeLists.txt

## Phase 4: User Story 2 - broken resource stops configure (P1)

**Independent test**: governance.r8_resources_manifest reports 11 refusals and 1 pass, OUT empty on every refusal.

- [X] T010 [US2] Add tests/resources/manifest_cases.cmake: planted scratch trees and manifests for missing file, digest mismatch, wrong manifest schema, unknown schema version, duplicate id, bad id, absolute path, traversal path, unknown mode, unknown kind, unlisted icon (11 refusals), plus the valid case; run the script mode for each, check exit code, the expected reason text and that OUT holds no file after a refusal; register `governance.r8_resources_manifest`
- [X] T011 [US2] Add rows for governance.r8_resources_digests and governance.r8_resources_manifest to tests/governance/dispositions.json

## Phase 5: User Story 3 - build record (P2)

- [X] T012 [US3] tools/evidence/build_record.cpp `buildInput`: any path under `resources/` is a build input; keep the MG-769 amendment-001 docs paths
- [X] T013 [US3] tests/evidence/build_record/build_record.cmake: planted case `r_resinput` (resources/design/tokens.json, resources/design/icons/play.svg, resources/ux/ia-catalogue.json, resources/MANIFEST.json changed; docs/notes.md not an input) with tests/evidence/build_record/expected/r_resinput.txt, registered beside r_docinput

## Phase 6: User Story 4 - prompt ids (P2)

- [X] T014 [US4] include/midigenesis/orchestration/prompt_kit.h, src/orchestration/prompt_kit.cpp: `requirePrompt(id, version)` returning `orch.prompt.unknown` ("unknown prompt <id> v<version|newest>")
- [X] T015 [US4] src/orchestration/llm_song_plan.cpp `render` and src/orchestration/melody_specialist.cpp use `requirePrompt` (an unknown id yields the error path, never a null dereference or fallback text)
- [X] T016 [US4] tests/core_standalone/prompt_kit_check.cpp: unknown id and unknown version refused with `orch.prompt.unknown` and no entry; existing pinned digests unchanged; a mock planner request has no credential value

## Phase 7: Polish

- [X] T017 Configure, build (agent-ninja-release, token) and run the feature tests plus `^(governance|docs)\.` and the touched areas (core shell/pianoroll, design, evidence build record, cli parity, gui catalogue tests); record results in this file's notes
  Result (2026-12-09, slot-1, build agent-ninja-release): feature and touched-area tests 61/62 (build/r8-test1.log; the one failure, cli.r8_install_tree_offline, fixed and passing in r8-test4/r8-test7); `^(governance|docs)\.` 373/380 (r8-test5.log). The 7 failures: known governance.r6_evidence_build_record, r6_spec_frozen_at_gate, temp_leak (listed, not fixed), and four caused by this group, fixed in a7f06d7c9 and 37dc93209 (r6_pin_manifest: moved-file digests classified as determinism pins; cmake_script_policy: cmake_minimum_required in cmake/MidiGenesisResources.cmake; r6_test_honesty: reasons for the four G5 drivers; r6_studio_catalog_docs: command catalog regenerated). Re-run after the fixes: 14/14 passed (r8-test7.log).
- [X] T018 If a docs/link check reports a Markdown link to a moved file, repoint only that link (no other docs edit); confirm no tracked file is left under the old resource locations other than the generated docs views, and no edit touched .autonomy/evidence, the frozen MG-769 record, registration files or docs/lab/paper
  T018: docs.check passed (no link to a moved file); no tracked file left at docs/mgl/grammar/diagnostics.json or docs/design; the branch diff touches nothing under .autonomy/evidence or docs/lab/paper and no registration file.

## Dependencies

T001 before T002; T003-T004 before T005, T009, T010; T005 before T017. US3 and US4 are independent of US1/US2.
Parallel: T006, T007, T008 (disjoint files); T012-T013 alongside T014-T016.

## Implementation strategy

MVP = US1 + US2 (move, manifest, validated embed). Then US3, US4, polish.
