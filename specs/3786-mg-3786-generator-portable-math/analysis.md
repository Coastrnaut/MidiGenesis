# Analysis (speckit-analyze, 2026-12-21)

| ID | Category | Severity | Location | Summary | Result |
|----|----------|----------|----------|---------|--------|
| C1 | Coverage | MEDIUM | SC-001, tasks.md | "equal on the three systems" cannot be shown by a task on this computer | the CI of the three systems runs the test; the assumption in the spec says so |
| I1 | Inconsistency | LOW | plan.md, spec FR-003 | the song text reader (`src/composer`) has only exact calls, so no task changes it | T007 puts it under the check |

FR-001 to FR-006 and SC-001 to SC-003 each have a task. No constitution conflict, no unmapped task, no open question.

## Results (Windows x64, Release, 2026-12-21)

- The note table was written by the build before the change (1107 rows: 204 editor, 897 strategy, 3 song, 3 refinement rows; the
  editor rows with -1 are named refusals). After the change all 1107 rows are the same: no stored or seeded output changed.
- Accuracy against 60 reference values: exp at most 1.7e-16 relative error (bound 2.3e-16), exp2 and pow at most 4.55e-16 (bound
  1e-14). The grids of exp and pow are pinned in `portable_math_check.cpp`.
- `governance.portable_math_calls` found one false call: `DecisionLog log(store, ...)` in `src/composer/album_loop_view.cpp` declares a
  variable. The check now skips a name that follows a type name; a self-test case keeps `return log(x)` a call.
- The identical output on Linux and macOS is shown by the same test in their CI, not on this computer.

## Planted faults

| Story | Fault | Caught by |
| --- | --- | --- |
| US1 | the polynomial of exp changed by one part in a million | `core.portable_math`: the exp and pow grids |
| US1 | a system exp, off in the last digits, in one generator | `governance.portable_math_calls`; the note table does not see it |
| US2 | a new `std::pow` call in `src/generators/` | `governance.portable_math_calls` |
| US3 | a row removed from the table | `backlog.cap_0504.ac02_generator_output_identical_across_libm`: the row is named |

Neither last-digit fault changed a note: notes are rounded, so the table alone does not catch them. The grids and the call check do.
- T009: `portable_math_check.cpp` is already a pin file. The note table has no row in the pin manifest: the manifest check of the
  whole repository already reports 118 unrelated problems on this branch, so a row could not be proven there. The table is guarded
  by its own test and by its rule "never changed in place".

Convergence (speckit-converge): 6 requirements, 3 success criteria and 3 stories checked against the code and tests; no open work.
