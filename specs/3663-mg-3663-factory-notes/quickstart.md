# Quickstart: MG-3663

1. Build `midigenesis` and `mg_core_tests` (through the build token).
2. `ctest --preset agent-ninja-release -R "core\.factory_notes|cli\.factory_notes|core\.factory_record|cli\.factory_record"`. Expected: all pass.
3. The CLI test builds a dev record (header, send, result, scores step, delivered state), writes the notes, checks them, appends a listen event, checks again (stale), rewrites them and checks them (clean).
