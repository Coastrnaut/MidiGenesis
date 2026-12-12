# Quickstart: validate MG-1092b

From the slot root, through the tokens (see CLAUDE.md slot rules):

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmd //c "start /belownormal /wait /b cmake --build --preset agent-ninja-release -j 8 & call exit %^errorlevel%"`
2. Tests (`-DPOOL=test`): `ctest --preset agent-ninja-release -j 8 --timeout 900 -R "r8_reliability_|r8_fault_map|util_save_atomic|project_large_import|workspace_legacy_import"`

Expected:
- `core.r8_reliability_write_real` passes, prints `project save, target is a folder code=io.backup` and no `FINDING` line.
- `governance.r8_fault_map` and `governance.r8_fault_map_planted` pass; F40-19 is `covered`.
- Project save and shared writer tests pass unchanged.
