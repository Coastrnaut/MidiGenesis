# Quickstart: validate MG-1425

1. Reconfigure (new test file is globbed): `cmake --preset windows-msvc-ninja` via `cmake/msvc_env.cmake`.
2. Build `mg_qt_tests` through the build token.
3. `ctest --preset agent-ninja-release -R "gui\.transport\.|test_loop_transport|test_midi_output|test_loop_region_audition|test_transport" --timeout 900`
   (offscreen environment is set by the registration).

Expected: the swap slot sees old samples up to the loop end and new samples from the next loop start with playback on; the external slot sees
three passes each starting with the region's first note, nothing past the end, 0 sounding notes at each wrap and after stop, and a queued
change heard from the next pass.
