# Quickstart: MG-1008

1. Build (agent wrapper) and run `ctest --preset agent-ninja-release -R "^governance\.r(8_build_timing_fixture|6_perf_runner_cmake)$"`
   through the test token: both pass on the planted fixture project.
2. After the paid window, in a quiet window only: time the product with
   `cmake -DPRESET=timing-ninja-release -DBINARY_DIR=build/timing-sample-1 -DLABEL=s1 -DOUT_DIR=<dir>
   -DSTEPS=configure,clean-build,warm-rebuild,noop-build -P cmake/build_timing.cmake` and read `s1.manifest.json`.
