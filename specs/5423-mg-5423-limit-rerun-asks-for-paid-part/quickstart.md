# Quickstart (MG-5423)

Offline, with the stand-in for Claude Code only.

1. Build midigenesis, midigenesis_ws, mg_core_tests and mg_qt_tests.
2. `ctest -R "^(core\.factory_run|cli\.factory_rerun_uncertain|cli\.factory_limit_wait|.*factory_panel)$"`: all green.
3. Apply each planted patch of this folder alone, build again: the test named in spec.md turns red. Take it back.
