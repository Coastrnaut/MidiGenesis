# Quickstart: MG-3689

Build (slot root, build token): `cmake --build --preset agent-ninja-release -j 8`.

Run the targeted tests (test token):

```text
ctest --preset agent-ninja-release -j 8 --timeout 900 -R "^(core\.factory_record_v2|cli\.factory_record|cli\.factory_post|cli\.factory_cli_route|cli\.factory_rebuild|cli\.factory_notes|cli\.factory_pick|cli\.factory_deliver|cli\.factory_parity|cli\.factory_reprove|core\.factory_)"
```

Expected: every test passes; version 1 tests unchanged. Manual check with a planted attempt record:
1. `factory record init song --header h2.json` (a version 2 study header).
2. Copy reply.txt into song, then `factory record event song --kind send ...`, then
   `factory record event song --kind result --attempt run/cells/001/attempt-1/record.json --file reply.txt ...`.
3. `factory record check song --study` passes only when the route reported a served model and the protocol is set.
