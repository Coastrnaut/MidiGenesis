# Quickstart: MG-3943

Configure again first (new source files; the presets suppress regeneration), then the combined build:
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target test_reasoning_verdict_line test_payload_inspector_dialog`

Run offscreen: `ctest --preset agent-ninja-release -R "^(test_reasoning_verdict_line|test_payload_inspector_dialog)$" --timeout 900`

Expected: 15 combinations give the core's verdict word with the table's reasons; before a call the "no call yet" line;
after a loopback check the line for that call's record; the existing provider studio test passes.
