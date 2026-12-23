# Analysis: MG-2345

| ID | Category | Severity | Location | Summary | Fix |
|----|----------|----------|----------|---------|-----|
| A1 | Inconsistency | MEDIUM | spec.md SC-002, plan.md Tests | Named the old corpus folder tests/r6/mgl/versions; `core.r6_mgl_version_corpus` reads versions-v3 (tests/core/CMakeLists.txt:1388) | Both now name versions-v3 |
| A2 | Measurability | MEDIUM | spec.md SC-002 | "equals the preview computed without this feature's list step" cannot be computed in one binary | SC-002 now asserts no list and no key; the step only adds fields |

Checked and consistent: `describeTransform` and `totalLength` exist (motif.h:33,38); `fixedCodes()` holds `mgl.sem.unknown_engine` (src/mgl/fixits.cpp:543-561), so F4 is plantable; `notesBeforeAndAfter()` is the engine case of fix_preview_check.cpp.

## Coverage

| Requirement | Tasks |
|-------------|-------|
| FR-001 | T002, T003, T005 (flat, nested, nested_transformed) |
| FR-002 | T003, T005 (long, lists_cap) |
| FR-003 | T004, T005 (corpus, theme_only) |
| FR-004 | T003 (after the motif stage, no generator), existing MG-160 tests in touched areas |
| FR-005 | T001, T006 |
| SC-001 | T005 |
| SC-002 | T005 corpus |
| SC-003 | T006, F4 |

Constitution: Qt-free core, offline, no grammar, prompt or stored-format change. No critical issues.
Requirements 8, tasks 8, coverage 100%. Open after fixes: 0.
