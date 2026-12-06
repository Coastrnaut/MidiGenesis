# Quickstart: Seeded-fault song set (MG-681)

From the slot root, after a Release build:

```powershell
ctest --preset agent-ninja-release -R "^(governance\.r6_fault_set_manifest)" --output-on-failure
```

Expected: 1 test, passed; the output lists planted and refused counts per class and the tampering cases.

Regenerate the committed files (only when the generator version is bumped):

```powershell
build/windows-msvc-ninja/Release/tests/mg_core_tests.exe r6_fault_set_check tests/fixtures tests/r6/faults --write
```

Write the fault songs for an experiment run (not committed):

```powershell
build/windows-msvc-ninja/Release/tests/mg_core_tests.exe r6_fault_set_check tests/fixtures tests/r6/faults --midi-out out/r6-faults
```
