# Tasks: plan against brief - progression and declarations before compile (MG-2269)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/brief-progression.md

**Feature CTest regex**:
`^(backlog\.cap_0627\..*|core\.brief_progression_field|core\.r6_mgl_diag_(registry|quality)|governance\.r6_mgl_diag_registry_fresh|mgl\.genre_style_field)$`;
touched areas: `core\.brief.*`, `cli\.mgl.*`, `mgl\..*` and `ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: roman numerals resolved in C major instead of the brief key → ac01 case b_minor fails (VI gives A, not G).
- F2: the comparison includes the bass note → ac01 case inversion fails (G/B reported).
- F3: a progression finding sets `preview.ok = false` → ac01 case exit_code fails (exit 5 instead of 0).
- F4: the declaration check moved after the compile stage → ac02 case compile_fail_plan fails (no key mismatch).

## Phase 1: Setup

- [ ] T001 Create tests/core_standalone/brief_progression_check.cpp (mg_core; modes `field`, `progression`, `declarations`;
  prints "brief_progression_check: OK") and tests/brief_progression.cmake registering `core.brief_progression_field`,
  `backlog.cap_0627.ac01_brief_progression_per_bar` and `backlog.cap_0627.ac02_plan_declaration_matches_brief_before_compile`
  (PASS_REGULAR_EXPRESSION, TIMEOUT 300), included from tests/CMakeLists.txt beside tests/adherence.cmake

## Phase 2: Foundational

- [ ] T002 Add `std::vector<std::string> progression` to `SongBrief` in include/midigenesis/composer/brief.h; in
  src/composer/brief.cpp add "progression" to the key list (~line 150), parse it ("0..64 items, each 1..16 bytes",
  else `composer.brief.limit`; a non-string item gives `composer.brief.field`) and write it in `briefToJson` only when
  non-empty
- [ ] T003 Mode `field`: a brief without the field gives a byte-equal `canonicalBriefText` and `briefHash` to the stored
  fixture; a brief with it round-trips; 65 items and a 17-byte item are refused
- [ ] T003b In tests/core_standalone/brief_progression_check.cpp mode `field`: the offline song request
  (`composer::requestFromBrief`, include/midigenesis/composer/brief.h:102, MG-1399) and every planner prompt text built from a brief are byte-equal for the same
  brief with and without `progression` (FR-007: the progression is never sent to a model)
- [ ] T004 Give MG-1966's `BriefValues` a `progression` member and fill it in src/cli/brief_options.cpp (if MG-1966 is not
  built yet, build its `BriefValues` reader as its spec states, shared files noted in spec Notes)

## Phase 3: User Story 1 - progression per bar (P1)

- [ ] T005 [US1] Add `checkProgressionAgainstBrief(const Document&, const BriefValues&)` to include/midigenesis/mgl/semantic.h
  and src/mgl/semantic.cpp as plan Design 3 states (buildTimeline + realizeHarmony, first span per bar, romanToChord in the
  brief key, triad class from intervals, notes only, at most 32 then one count note)
- [ ] T006 [US1] Add registry rows `mgl.sem.brief_progression_bar` and `mgl.sem.brief_no_progression` (severity `n`) to
  src/mgl/diagnostic_registry.cpp and regenerate the export of `governance.r6_mgl_diag_registry_fresh`
- [ ] T007 [US1] Call it in the `--brief` join loop of src/cli/mgl_cli.cpp (~line 333) after the genre check
- [ ] T008 [US1] Mode `progression` cases: b_minor (Bm G D E against i VI III VII: one note, bar 4, A asked, E in plan),
  match, inversion (G/B), extension (Gmaj7), no_progression, no_key, no_harmony, longer_than_song, bad_roman, two sections
  with different harmonies, exit_code (validate exit unchanged)

## Phase 4: User Story 2 - declarations before compile (P1)

- [ ] T009 [US2] Mode `declarations`: brief D minor 90 BPM 3/4 against a plan in C major 120 BPM 4/4 gives the three
  MG-1966 codes; compile_fail_plan (only a compile-stage error) still gives the key mismatch from `checkPlan`'s
  generator-free stages

## Phase 5: Polish

- [ ] T009b Run `mgl.genre_style_field` (tests/cli/mgl_genre_style.cmake) and update only expectations of the added
  "progression not stated" note, if it checks the full --brief output
- [ ] T010 Run planted faults F1-F4, record and revert
- [ ] T011 Run the feature regex, touched areas and the product preset through the test token

## Dependencies

T001-T004 first (T004 needs MG-1966's reader); US1 and US2 are independent after that; T010-T011 last.

## Implementation strategy

US2 is small once MG-1966 is in; US1 is the new work and the MVP of this id.
