# Quickstart: MG-1012

1. Reconfigure the slot tree (tests/build.cmake changed) through the build token; run
   `ctest --preset agent-ninja-release -R "^build\.(repro_manifest|ci_signal_policy)$"` through the test token.
2. By hand on any folder (never under out/r6-evidence):
   `cmake -DMODE=write -DDIR=build/windows-msvc-ninja/Release -DOUT=<tmp>/a.txt -P cmake/repro_manifest.cmake`.
3. After the paid window (lead, WIN): start windows-ci manually with `repro: true`; read the uploaded manifests,
   the compare result and the scan findings; localise remaining differences by cause class (planning note F27 §5).
