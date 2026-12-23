# Quickstart: MG-3041

1. Build `mg_core_tests` and `midigenesis` through the build token.
2. Run the CTest regex of [tasks.md](tasks.md); all pass.
3. `midigenesis analyze song.mid --by-role` shows `byRole` ([contract](contracts/by-role.md)); without `--by-role` the output is unchanged.
