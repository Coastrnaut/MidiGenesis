# Tasks: MG-1471 located line clash report

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md), [contracts/line-clashes.md](contracts/line-clashes.md)

## Phase 1: Setup

- [x] T001 Declare `LineFindingKind`, `LineFinding`, `ClashReport`, `lineClashes`, `lineClashText` and `lineFindingKindName` in include/midigenesis/analysis/line_clashes.h ("boundary == (sectionA != sectionB)"; bar and beat 1-based; section "(none)" outside every section)

## Phase 2: User Story 1 - Located clashes, doublings apart (P1)

Independent test: `backlog.cap_0148.ac01_locate_line_clashe_across_section_bo`.

- [x] T002 [US1] Implement the pitched-part filter, the overlap sweep, the classification (edit::isClash, unison, octave) and the location fields in src/analysis/line_clashes.cpp
- [x] T003 [US1] Implement `lineClashText` (kind, bar, beat, section or "A -> B", parts, note names, interval; count line) in src/analysis/line_clashes.cpp
- [x] T004 [US1] Write tests/analysis/line_clashes_check.cpp: held pad across A->B against the lead (boundary clash located at B bar 1 beat 1), bass unison doubling, octave doubling, an in-section clash, drum and same-part exclusions, touching notes, the empty song, the text lines and counts

## Phase 3: Polish

- [x] T005 Register the test in tests/analysis/CMakeLists.txt (PASS_REGULAR_EXPRESSION "line_clashes_check: OK", TIMEOUT 300)
- [x] T006 Reconfigure, build through the build token and run `-R "^backlog\.cap_0148\."`

## Dependencies

T001 → T002 → T003; T004 after T001; T005 → T006.

## Converge (2026-12-18)

Assessed the code against spec, plan, contracts and tasks after the Release build of feat/w1-g014-evaluation: every FR
and task is built and its tests pass (`ctest --tests-from-file`, 10/10 group tests passed). No remaining work appended.
