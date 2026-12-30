# Tasks: Section-anchored velocity arc (MG-2116)

**Input**: specs/2116-mg-2116-exported-midi-or-package-system-measure/ (plan.md, spec.md, research.md, data-model.md, contracts/)

**Feature CTest regex**: `^backlog\.cap_0500a\.ac01_velocity_arc_section_start$`; touched areas:
`^core\.(pipeline|production_midi)|^cli\.(help_output|beat_feel)$|^cli\.midi_export|^backlog\.cap_0179\.` plus
`ctest --preset agent-ninja-product` (CMake files change).

**Planted faults** (in the test only): `mid-section-minimum` (spans shifted two bars late; the "softest in the first bar" verdict
must fail) and `off-changes-output` (recorded default hash altered by one byte; the byte-identity verdict must fail).

## Phase 1: Setup

- [ ] T001 (2026-12-30: done in another place than planned. The hash of the file made before the feature stands in spec.md, Clarifications, session 2026-12-24, and cli.g16_generate_export_e2e compares with it, not velocity_arc_section_check.cpp; Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log) Before any product edit, on main: generate the fixture (fixed preset, seed 7, form `a:6,b:8,c:4`) and record its SMF sha256 as a constant for tests/core_standalone/velocity_arc_section_check.cpp

## Phase 2: Foundational

- [X] T002 include/midigenesis/generators/generators.h:212: add `struct ArcSpan { Tick start = 0, firstBarEnd = 0, end = 0; };` and `std::vector<ArcSpan> sectionSpans;` to `HumanizeOptions` ("sorted by start, start < firstBarEnd <= end; empty = phrase arc")
- [X] T003 src/generators/rhythm_arrangement.cpp `humanize` (~936): when `sectionSpans` is non-empty and the note's original start is inside the earliest-starting span containing it, use `x = (start - s)/(e - s)`, `xf = (firstBarEnd - s)/(e - s)`, shape `sin(pi*x)` for x <= 0.5 else `max(sin(pi*x), sin(pi*min(xf, 0.5)))`; otherwise today's phrase formula; keep the three gaussian draws in the same order with no new draw

## Phase 3: User Story 1 - Dynamics that breathe with the form (P1)

**Independent test**: in the 1/7/15 fixture, 3 of 3 sections have their arc minimum in their first bar; off = recorded sha256.

- [X] T004 [US1] include/midigenesis/generators/song.h `ComposeRequest`: add `std::string velocityArc;  // MG-2116: "" or "phrase" = today, "section" = per-section arc`
- [X] T005 [US1] src/generators/song.cpp: at the humanize call (~1238), when `req.velocityArc == "section"` fill `ho.sectionSpans` from `c.sections` (`barToTick(startBar)`, `barToTick(startBar + 1)`, `barToTick(startBar + bars)`); add report note "velocity arc: per section" beside the kick-bass note (~987)
- [X] T006 [US1] src/export/package.cpp: write `velocityArc` only when "section" (~820); read `asString()` (~858), absent = ""; only the exact value "section" turns the route on
- [X] T007 [US1] src/cli/main.cpp: add `velocity-arc` to the generate value options (~145); `phrase`/`section` set the field, anything else `cli.bad_velocity_arc` exit 2 naming both values; help line (~231) gains `[--velocity-arc phrase|section]`; update tests/cli/help_output.cmake if it pins that line
- [X] T008 [US1] Write tests/core_standalone/velocity_arc_section_check.cpp: (a) unit humanize, spread/timing/gate 0, phraseArc 1, every beat over spans at bars 1/7/15 (6/8/4 bars): each minimum in the first bar, no later note lower; (b) empty spans equal the phrase formula; (c) composeSong "" and "phrase" equal the T001 hash, "section" differs; (d) request JSON: "" writes no key, "section" round-trips; (e) composeSong with a form whose later section shares an earlier one: its first bar still holds its arc minimum (spread 0 through a test preset copy with `humanize.velocity = 0`); planted `mid-section-minimum` and `off-changes-output` rejected; print `velocity_arc_section_check: OK`
- [X] T009 [US1] Register in tests/generators/CMakeLists.txt (pattern of production_midi_check, line 74): `mg_test_program(mg_core_tests velocity_arc_section_check core_standalone/velocity_arc_section_check.cpp)`, link mg_core, `mg_apply_flags`, `add_test(NAME backlog.cap_0500a.ac01_velocity_arc_section_start ...)` with PASS_REGULAR_EXPRESSION `velocity_arc_section_check: OK`

## Phase 4: Polish

- [ ] T010 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: backlog.cap_0500a.ac01, ac02 and ac03 and the 15 tests of the touched areas that the gate runs Passed; the log is the run of the product guards; no golden change was named for this feature) Run the feature regex, the touched-area regex and `agent-ninja-product` through the test token; report that no golden changes

## Dependencies

T001 first (needs unchanged main); T002-T003, then T004-T007, then T008-T009, then T010.

## Parallel examples

T006 and T007 (different files) after T004.

## Implementation strategy

One increment, about 1.5 h; no split. No metric, registry or GUI change.
