# Quickstart: MG-2276

1. Build: `cmake -P cmake/msvc_env.cmake -- cmake -DSLOTS=5 -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release -j 5 --target mg_core_tests midigenesis`
2. Test: `ctest --preset agent-ninja-release -R "^backlog\.r8_003\." --timeout 900` (through the test token).
3. Expected: both tests print their OK line. The planted cases inside them (option off: no block; planted writer
   fault: conductor listed as untouched change) are checked by the same drivers.
4. Manual: `midigenesis export song.mgproj --dir out/x --no-audio --length-report` prints an `export_length:` line and
   out/x/<name>/export_report.json has a "length" key.
