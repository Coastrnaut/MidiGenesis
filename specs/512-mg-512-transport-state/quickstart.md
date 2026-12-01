# Quickstart: MG-512 Transport state

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "transport|test_studio|test_instrument_preview|test_composer_workbench|test_playback"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.transport
```

Expected results:

- `test_transport_state`: every owner-transition pair passes, and the identical-script check passes for all owners.
- `core.transport_standalone` prints `transport_check: OK`.
- `test_transport_service`: after preemption, the next player read is all zeros.
- `test_studio` ownership: preview, then main Play, gives the song as owner and the preview preempted.

There is no device output in tests. Real speaker playback is an owner-pending manual check.
