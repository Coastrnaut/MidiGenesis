# Quickstart: check it by hand

1. `mg_core_tests temp_root_probe leave` with `TEMP` set to an empty folder: the folder is empty afterwards.
2. The same with `MG_KEEP_TEMP=1`: one folder `mgt-...` stays and its path is printed.
3. `mg_core_tests temp_root_probe die` leaves one folder; `mg_core_tests temp_root_probe leave` removes it.
4. Tests: `ctest -R "^(core\.test_temp_root|governance\.r6_gate_temp|governance\.temp_leak_extended)$"`.

What must happen in each case: [contracts/run-folders.md](contracts/run-folders.md).
