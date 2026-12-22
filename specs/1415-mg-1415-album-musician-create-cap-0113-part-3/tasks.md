# Tasks: Album motif analysis across transposition and album order (MG-1415)

**Input**: plan.md, spec.md, data-model.md, contracts/album-motif-order-links.md, research.md
**Tests**: requested (AC-4, FR-008).

## Phase 1: Setup

- [ ] T001 Add the songs for mode `motif` to tests/cli/studio/album_g146/album_g146_check.cpp: a song three variant whose accompaniment carries other chords (a KEYS comp track) and a broken variant with one changed interval

## Phase 2: Foundational

- [ ] T002 Declare albumMotifOrderLinks / albumMotifOrderLinksJson in include/midigenesis/analysis/album_motif_order_links.h (schema "mg.album.motif_order_links/1"; shuffled null with note "no other order (one track)")

## Phase 3: User Story 1 - A transposed, re-harmonised motif is found (P1)

**Independent test**: `cli.studio.album_motif_transposed`.

- [ ] T003 [US1] Mode `motif`: map the EP (t1 motif, t2 none, t3 +5 over other chords); assert whole uses in t3 with +5 and none in t2; planted faults: an exact-pitch search of t3's notes for the motif pitches finds nothing; the broken variant has no whole use, in tests/cli/studio/album_g146/album_g146_check.cpp

## Phase 4: User Story 2 - Link result for the album order and a shuffled order (P2)

- [ ] T004 [US2] Implement src/analysis/album/album_motif_order_links.cpp: pairs and linked counts for the album order and the first of at most 1,000 seeded Fisher-Yates shuffles that differs (linked = both measured and a whole use, type not fragmented)
- [ ] T005 [US2] Add `--order-links` to src/cli/studio/studio_album_motifs.cpp (catalog param and output description, flag registration); the map member stays byte-identical; seed from inv.seed, default 20261203
- [ ] T006 [US2] Extend mode `motif`: album order 2 pairs 0 links; shuffled order differs, links recomputed from the per-song results; same seed twice byte-identical; without the option the output equals the pre-feature output (no order_links member, map unchanged); a one-track album gives shuffled null with "no other order (one track)"
- [ ] T007 [US2] Register `cli.studio.album_motif_transposed` (PASS "album_g146_check: OK motif") in tests/core/CMakeLists.txt

## Phase 5: Polish

- [ ] T008 Regenerate generated files with cmake/regen_generated.cmake (catalogue, CLI reference, studio.py api block, parity map, interface index) and check the interface index has 0 defects
- [ ] T009 Add the core-step dropped row for cli.studio.album_motif_transposed; build and run the targeted tests

## Dependencies

T002 -> T004 -> T005 -> T006; T001 -> T003 -> T006 -> T007; T008, T009 last.
