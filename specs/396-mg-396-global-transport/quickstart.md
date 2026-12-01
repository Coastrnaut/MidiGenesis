# Quickstart: MG-396

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_transport|test_global_transport|^test_studio$|test_track_mixer|test_instrument_preview|test_key_audition|test_keyboard_action_map" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_transport
```

Expected: `shell_transport_check: OK (2000 random positions)`; Qt suites pass. See [contract](contracts/transport-contract.md).
