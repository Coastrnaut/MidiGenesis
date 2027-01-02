# Quickstart (MG-4931)

1. Build `mg_qt_tests`.
2. `ctest -R "mg4737_promotion_window"`: the cases `noKeepsTheSavedEdit` (Run controls, A/B panel) and `noWithoutWaitingEdits`.
3. Put today's texts back (the patch outside the repository): `noKeepsTheSavedEdit` fails.
