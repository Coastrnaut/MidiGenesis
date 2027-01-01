# Quickstart (MG-4968)

1. Build `mg_core_tests`, `mg_studio_tests` and `mg_qt_tests`.
2. `ctest -R "mg4968|mg4151|mg4156|mg_3050|cap_0534"`: the example by command line and window, and the neighbours.
3. With each planted fault (a patch outside the repository) the named test is red; without it, green.
