# Quickstart: MG-2318

1. Build `mg_core_tests midigenesis` through the build token (see group brief).
2. `ctest --preset agent-ninja-release -R "^backlog\.r8_045\." --timeout 900` through the test token.
3. Expected: three OK lines. Planted contrasts (sidecar off, V2 writer, song without the late change) are inside.
4. Manual: `midigenesis export song.mgproj --dir out/x --no-audio --ai-disclosure` writes out/x/<name>/ai_disclosure.json.
