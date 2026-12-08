old: tests/scripts/timeline_readonly_check.py assertions: 16 new: tests/scripts/timeline_readonly_check.cmake
guard: old=if(Python3_EXECUTABLE) new=none (cmake -P needs no interpreter guard; recorded guard change, T2)

Counting rule (research R6): one site per planted self-test list entry (8 forbidden, 3 allowed) and one per
`errs.append(` call. Old line `N.k` is the k-th list entry on line N. Subject: include/midigenesis/timeline/*.h,
src/timeline/*.cpp and the MG_CORE_MODULES line of src/CMakeLists.txt (source text only).

| old line | old assertion (message or condition) | group | new id | kind |
|---|---|---|---|---|
| 21.1 | not detected: `#include "midigenesis/workspace/schema.h"` (FORBIDDEN_INCLUDE) | selftest | TRO-001 | exact |
| 21.2 | not detected: `#include <QWidget>` (FORBIDDEN_INCLUDE) | selftest | TRO-002 | exact |
| 22.1 | not detected: `#include "midigenesis/qt/x.h"` (FORBIDDEN_INCLUDE) | selftest | TRO-003 | exact |
| 22.2 | not detected: `auto s = saveProject(c, p);` (FORBIDDEN_CALL) | selftest | TRO-004 | exact |
| 23.1 | not detected: `std::ofstream f(path);` (FORBIDDEN_CALL) | selftest | TRO-005 | exact |
| 23.2 | not detected: `FILE* f = fopen(p, "w");` (FORBIDDEN_CALL) | selftest | TRO-006 | exact |
| 24.1 | not detected: `Json toJson(const Timeline& t) {` (FORBIDDEN_DEF) | selftest | TRO-007 | exact |
| 24.2 | not detected: `Result<Timeline> fromJson(const Json& j);` (FORBIDDEN_DEF) | selftest | TRO-008 | exact |
| 25.1 | false positive: `#include "midigenesis/core/project.h"` | selftest | TRO-009 | exact |
| 25.2 | false positive: `return sha256Hex(toJson(song).dump());` | selftest | TRO-010 | exact |
| 25.3 | false positive: `Json scopeJson(const RangeSelection& s);` | selftest | TRO-011 | exact |
| 38 | "ERROR no timeline sources found" | sources | TRO-012 | exact |
| 42 | "ERROR timeline is not an MG_CORE_MODULES entry" | modules | TRO-013 | exact |
| 47 | "ERROR <file>:<n>: forbidden include: <line>" | include | TRO-014 | exact |
| 49 | "ERROR <file>:<n>: persistence/file call: <line>" | call | TRO-015 | exact |
| 51 | "ERROR <file>:<n>: serialization of the read model: <line>" | def | TRO-016 | exact |

Regex note: Python `\b` and `\s` are written for CMake regular expressions as a non-word character or line edge and
`[ \t]`; the planted self-test lines and the mutation cases (include, call, def) show the same verdicts.
