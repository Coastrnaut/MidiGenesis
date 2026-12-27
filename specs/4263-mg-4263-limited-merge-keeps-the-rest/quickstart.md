# Quickstart: MG-4263

1. Configure (CMake files changed), then build `midigenesis_ws mg_core_tests mg_studio_tests mg_qt_tests` (preset
   agent-ninja-release, -j 5, build token).
2. The feature's own tests: `ctest --preset agent-ninja-release -R "mg4263"`. Expected: all pass. They are
   `core.mg4263.*` (the storage rule, the records, older workspaces, made-up songs with fixed seeds),
   `backlog.mg4263.ac01`, `ac02`, `ac04` to `ac07` (the real midigenesis_ws; `ac03`, the decisions, is in `core.mg4263.merge_rest`) and
   `backlog.mg4263.ac01_window`, `ac05_window`, `ac06_window`, `ac07_window` (the merge and storage windows, offscreen).
3. Neighbours: `^core\.(workspace|selective|r6_studio|r6_parity)|merge|promot|backlog\.mg4159|backlog\.mg4112|plan_bridge|storage|candidate|note_origin|propose_selection|parity|audit|catalog|package|project`.
4. By hand, a draft that changes a note on track 1 and one on track 2:
   - `studio branch merge --from idea --branch main --track 1 ...` names track 2 in `left_out` and says `partial: true`;
   - the same merge without `--track` then brings the change on track 2 only, without a question;
   - once more: refused, `ws.merge.nothing`;
   - undo on main, then merge again: the change on track 2 is offered again, the one on track 1 is not;
   - `studio storage cleanup` after the first merge does not offer the draft, and names track 2 in `left_over`.
5. A workspace from a program before this feature: the whole merge lists the change on track 2 in `earlier_partial`.

Fields and codes: [contracts/merge-rest.md](contracts/merge-rest.md). Planted faults: tasks.md T060.
