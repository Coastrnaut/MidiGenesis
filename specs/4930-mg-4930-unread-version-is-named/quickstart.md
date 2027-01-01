# Quickstart (MG-4930)

1. Build `mg_core_tests mg_qt_tests`.
2. `ctest -R "mg4930|mg4929_merge_window"`: a damaged version in the middle, the draft's own version damaged, a draft that takes nothing out.
3. Put today's code back (the patch outside the repository): `cli.mg4930.unread_version` fails.
