---
description: "Task list for MG-695 album checks"
---

# Tasks: Album checks: palette, signature, arc baseline and order profiles (MG-695, R6-056)

**Input**: `specs/695-mg-695-album-checks-palette-signature-arc-baseline-and/` (plan.md, spec.md, research.md,
data-model.md, contracts/album-checks.md, quickstart.md)

**Tests**: requested (named tests core.r6_album_palette, core.r6_album_arc_shuffle, core.r6_album_dup_screen; test-first).

## Phase 1: Setup

- [X] T001 Create `tests/r6/album_checks/` with a README naming the three checks and their fixtures (frozen R6-004 songs, hand-built readings) in tests/r6/album_checks/README.md
- [X] T002 Register core.r6_album_palette, core.r6_album_arc_shuffle and core.r6_album_dup_screen (mg_test_program into mg_core_tests, link mg_core, PASS_REGULAR_EXPRESSION "<prog>: OK") in tests/core/CMakeLists.txt

## Phase 2: Foundational (blocking)

- [X] T003 Declare the order-profile catalogue (`OrderProfile{name, rule}`, `orderProfiles()`, `isOrderProfile()`, `orderProfileScore(name, readings, margin)`) and `Album::orderProfile` (`std::optional<std::string>`, "absent = no profile chosen; written only when set") in include/midigenesis/composer/album.h
- [X] T004 Declare `ArcBaseline`, `arcBaseline(album, readings, std::optional<std::string>, seed = 20261203)`, `AlbumChecks`, `checkAlbumConstraints(album, scores)`, `DuplicationScreen`, `duplicationScreen(album, scores, std::optional<double>)` and the three JSON writers in include/midigenesis/composer/album_metrics.h

## Phase 3: User Story 1 - palette and signature checked (P1)

**Goal**: a declared palette or harmonic signature that the realised tracks break is reported per track.
**Independent test**: core.r6_album_palette.

- [X] T005 [US1] Write the test first: planted palette violation (program outside the palette on a pitched part) reported as {track, part, program}; drums ignored; empty palette not_applicable; unproduced track not_measured; signature found with its 1-based bar, absent -> fail, empty signature not_applicable; canonical JSON stable twice in tests/r6/album_checks/album_palette_check.cpp
- [X] T006 [US1] Implement the palette check (pitched rule: role not Drums/Percussion, channel != 9) and the signature check (tokens split on '-', roman reduced to its numeral, consecutive duplicates merged, contiguous match) plus `albumChecksToJson` in src/composer/album_metrics.cpp

## Phase 4: User Story 2 - arc baseline and order profiles (P1)

**Goal**: the arc report shows the observed order against the shuffle distribution for a chosen profile.
**Independent test**: core.r6_album_arc_shuffle.

- [X] T007 [US2] Write the test first: 6-track readings with known best and worst orders per profile (classic-v1, rise-v1, arch-v1); 720 orders exhaustive; readings built so the lowest and highest classic-v1 scores are each reached by at most 1% of the orders, the known best order scores percentile >= 99 and the known worst <= 1 (SC-002), best_score equals the observed score of the best order; no profile -> outcome no_profile, "no profile chosen", 0 orders; 10-track album sampled 10,000 orders, seed-deterministic; unknown profile -> ws.album.order_profile; `order_profile` round-trips through albumToJson/albumFromJson and AlbumService commit + reopen and is named in the exportBundle manifest (FR-006); albums without it keep their canonical bytes; arc_template rise-v1 validates and checkArc reports rise-v1_order in tests/r6/album_checks/album_arc_shuffle_check.cpp
- [X] T008 [US2] Implement the catalogue and scores, the optional `order_profile` field (written only when set, validated with ws.album.order_profile), `arc_template` accepting catalogue names, checkArc `<profile>_order` for non-classic templates and sequenceAlbum minimising the template score in src/composer/album.cpp
- [X] T009 [US2] Implement `arcBaseline` (exhaustive n <= 8, else 10,000 Fisher-Yates shuffles from RandomStream(seed); mid-rank percentile = 100 x (worse + equal / 2) / orders) and `arcBaselineToJson` in src/composer/album_metrics.cpp

## Phase 5: User Story 3 - duplication screen (P2)

**Goal**: near-duplicate track pairs are flagged against a stated threshold.
**Independent test**: core.r6_album_dup_screen.

- [X] T010 [US3] Write the test first: album of frozen R6-004 songs plus a near-duplicate pair (a song and its transposed copy) flagged at the provisional 0.5 threshold; distinct songs clear; caller threshold reported caller_set; threshold 0 or > 1 -> ws.album.dup_threshold; fewer than 2 produced tracks not_applicable; JSON names representation interval, n 6, version mg-743/1 in tests/r6/album_checks/album_dup_screen_check.cpp
- [X] T011 [US3] Implement `duplicationScreen` on the MG-743 interval representation (no own fingerprint code) and `duplicationScreenToJson` in src/composer/album_metrics.cpp

## Phase 6: Polish

- [X] T012 Build agent-ninja-release; run `ctest -R "album"` (new tests plus existing core.album / core.album_metrics stay green) and record logs under .autonomy/evidence/MG-695/
- [X] T013 Confirm mg_core stays Qt-free (configure-time link check) and no new hash-bearing file needs a pins-manifest rule; update quickstart.md if commands changed

## Dependencies

T001-T004 before every story. US1, US2, US3 are independent after Phase 2 (all write album_metrics.cpp, so their
implementation tasks run sequentially; their tests can be written in parallel). T012-T013 last.

## Parallel examples

T005, T007 and T010 (three test files) can be written together.

## Implementation strategy

MVP = US1 (palette + signature: closes "declared but never checked"). Then US2 (arc baseline), then US3.

## Implementation notes (2026-12-06)

- Lead decision (reversible), FR-007: an unknown `arc_template` keeps the existing `ws.album.field` (the existing
  core.album test pins it, FR-010); `ws.album.order_profile` is for `order_profile` and the `orderProfile` argument.
- Lead decision (reversible), FR-002: MGL-compiled songs store chord symbols only, so the realised romans are read by
  the theory song adapter (`voicedPassageFromComposition`: root and quality against the key at the onset; the stored
  roman is its fallback), exposed as `realisedRomans`; without it the signature check could never pass on R6-004 songs.
- SC-002 readings: distinct energies 0.1 apart leave the classic-v1 extremes to more than 1% of orders (45 or 8); the
  test uses energies 0.48, 0.48, 0.36, 0.44, 0.77, 0.68 with tempos 110, 96, 131, 103, 124, 117 (best 6 orders,
  worst 2); rise-v1 and arch-v1 use the distinct set.
- Sampled baselines: the percentile is over the 10,000 sampled orders (the observed order is one of the orders only in
  the exhaustive method).
- `album_store.cpp` unchanged: it persists `albumToJson`, which carries `order_profile` (persistence tested).
- The `--order-profile` CLI option is MG-702's (studio album arc); this feature ships the API.
