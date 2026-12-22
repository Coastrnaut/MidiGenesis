# RESUME MG-2778
Base: `git diff main -- CMakePresets.json` empty; 19 configure presets, macos-base CMAKE_OSX_DEPLOYMENT_TARGET 26.0.
Done: specify..analyze. Next: implement T002-T009 (script tests/governance/portability/macos_deployment_target_test.cmake, registration in tests/governance/CMakeLists.txt).
Run: cmake -DROOT=. -DWORK=<scratch> -DPART=ac01 -P tests/governance/portability/macos_deployment_target_test.cmake
