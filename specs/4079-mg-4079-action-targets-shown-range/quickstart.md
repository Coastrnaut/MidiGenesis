# Quickstart

1. Build `mg_core_tests` and `mg_studio_tests` (preset `agent-ninja-release`).
2. Run `ctest --preset agent-ninja-release -R "mg4079|cap_0211|context_ai_actions|proposal_review|layered_roll|context_inspector|timeline|branch_switch|task_event|composer_workbench|mg4443|mg4048" -j 8 --timeout 900`.
3. By hand, with a stand-in or no model: click a note in bar 20, click bar 4 and Shift+click bar 6 in the timeline, press Ctrl+Alt+G. The window says "bars 4-6"; the inspector's title
   is "Bars 4-6". Press Esc, click the note again: the timeline says that its bars are not in use, and Ctrl+Alt+G says "bar 20".

Expected: all green; each planted fault of [tasks.md](tasks.md) turns its test red.
