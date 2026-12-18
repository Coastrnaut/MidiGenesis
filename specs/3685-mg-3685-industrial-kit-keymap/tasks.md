# Tasks: Industrial kit keymap for the silent and length guards (MG-3685)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/keymap-profile.md, quickstart.md
**Tests**: the spec's success criteria need them (SC-002..004), so test tasks are included.

## Phase 1: Setup

- [ ] T001 Write resources/kit/keymaps/industrial-full4.json from the private records (read only) as derived in research.md R2: schema mg.kit.keymap/1, 18 lanes keyed by the exact track names, "shift -127..127", "ranges [[lo, hi]]" and "probed [[lo, hi]]" 0..127 with lo <= hi; sources with each record's sha256 and the per-lane source list; note naming the unmapped lanes
- [ ] T002 Add kind `kit.keymap` to cmake/MidiGenesisResources.cmake (allowed kinds, embed rows into the embedded text table, header comment) and the row `kit.keymap.industrial-full4` (consumer mg_core, mode embed, sha256) to resources/MANIFEST.json

## Phase 2: Foundational

- [ ] T003 Declare `profileKeymap(std::string_view profile)` (error `sound.keymap_profile`) and `keymapProfiles()` in include/midigenesis/analysis/must_sound.h; implement in src/analysis/must_sound.cpp from the embedded bytes through readKeymap

## Phase 3: User Story 1 - industrial songs checked against the industrial kit (P1)

- [ ] T004 [US1] `--keymap-profile` (param keymap_profile, enum ["industrial"]) in src/cli/studio/studio_sound.cpp: exclusive with --keymap (usage exit 2), result `keymap_profile` when used; catalog schema and usage text
- [ ] T005 [P] [US1] Profile cases in tests/analysis/must_sound_check.cpp: 18 lanes, hash equals canonicalAscii fingerprint of the file bytes, unknown profile refused, key 23 on "12 Guitar left chug" silent, "01 Kick" not listed

## Phase 4: User Story 2 - product and oracle agree on industrial cases (P1)

- [ ] T006 [US2] scripts/experiments/review/tests/industrial_keymap_test.py: planted industrial MIDI (lanes with the kit's track names); cases silent 47 on lane 12, lead trigger outside 60..104 unknown on lane 17, new keys on 01 Kick and 24 Piano and bells unknown, a too-short note on lane 09, an all-mapped step that passes; product `--keymap-profile industrial` vs review_evidence silent_new/length_check with the resource file: every field equal; both options exit 2; register in tests/cli/CMakeLists.txt

## Phase 5: User Story 3 - accept.py selects the same map (P2)

- [ ] T007 [US3] scripts/experiments/review/accept.py `--keymap-profile industrial`: manifest row path, sha256 check (stale -> usage error 2), exclusive with --keymap, then as --keymap; docstring
- [ ] T008 [US3] accept_test.py cases (scripts/experiments/review/tests/accept_test.py): profile loads the pinned map, stale refused, exclusive

## Phase 6: Polish

- [ ] T009 Regenerate the CLI catalog and reference docs and the studio.py api block; docs/cli/README.md note
- [ ] T010 Targeted tests (analysis.must_sound, industrial_keymap, sound parity, accept tests, catalog/governance) pass

## Dependencies

T001-T002 -> T003 -> US1 -> US2; US3 needs T001-T002 only. Polish last.

## Implementation strategy

MVP = US1 + US2; US3 brings accept.py onto the same file.
