# Contract: macos_deployment_target_test.cmake

Invocation: `cmake -DROOT=<repo> -DWORK=<dir> -DPART=ac01|ac02 -P tests/governance/portability/macos_deployment_target_test.cmake`

Output on success (one line, exit 0):
- ac01: `backlog.r8_505.ac01: OK (macos-base CMAKE_OSX_DEPLOYMENT_TARGET <value>, 4 planted refused)`
- ac02: `backlog.r8_505.ac02: OK (<n> macOS presets reach macos-base: <names>; <m> other presets clear; 4 planted refused)`

Refusal of the real file: a line `FAIL <part>: <preset>: <reason>` and a fatal error (exit != 0).
A planted copy that is accepted: `FAIL <part>: planted '<label>' was accepted` and a fatal error.
Missing ROOT, WORK or PART, or an unknown PART: fatal usage error.
Reads only `<ROOT>/CMakePresets.json`; writes only under `<WORK>`.
