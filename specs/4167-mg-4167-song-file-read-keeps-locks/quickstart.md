# Quickstart: MG-4167

Build (slot root, through the build token):
`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target mg_qt_tests`

Run:
`cmake -P cmake/msvc_env.cmake -- cmake -DPOOL=test -P cmake/build_token.cmake -- ctest --preset agent-ninja-release -j 8 --timeout 900 -R "backlog\.mg4167\.|backlog\.r8_511\.|workspace\.mg2784_fallback_guard|test_fault_disk_access|fault_disk"`

Expected on Windows: all pass; ac01 and ac01_save print their skip reason. On Linux (linux-ci) all four run (planted order: lock gone); on macOS ac01 finds the lock held in the product's order and
says what the planted order did; ac01_save skips. Planted check: ac01 itself runs the planted order; on Linux it must see the lock gone there, on macOS either answer passes and is printed.
