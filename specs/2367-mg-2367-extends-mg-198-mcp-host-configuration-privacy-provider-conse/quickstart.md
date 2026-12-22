# Quickstart: MG-2367

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis_mcp`
2. Test: `ctest --preset agent-ninja-release -R "^(backlog\.r8_094\.ac01|mcp\.print_config.*|unit\.mcp_host_config.*)$"`
   (through the test token). Expected: `mg2367_readiness_check: OK` and two `planted fault ...: caught` lines.
3. By hand: `midigenesis_mcp --print-config all --exe C:\work\build\x\midigenesis_mcp.exe` ends with the readiness section and
   step 1 `[action needed]`; with `--exe C:\Apps\MidiGenesis\midigenesis_mcp.exe` step 1 is `[ready]`. No host is started.
