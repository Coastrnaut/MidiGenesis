# Quickstart: usage reader diagnostics (MG-3773)

1. Build midigenesis_ws, mg_qt_tests (cli factory tests), mg_core_tests and the fake Claude Code.
2. `ctest -R "^ai\.cli_usage_reader$"`: masking of a planted e-mail and token, the 64 KiB cut, `raw_file` (AC-3).
3. `ctest -R "^cli\.factory_auto_usage$"`: garbled on all four tries pauses after four log lines, each with its reason and saved
   file, the last named (AC-1; the waits replaced by `MG_FACTORY_USAGE_RETRY_MS`); garbled once then a
   good report continues (AC-2); two concurrent readers both read (AC-4); nothing is sent to a model (AC-5).
4. `ctest -R "^core\.factory_run$"`: the failure note appears in the pause message.
