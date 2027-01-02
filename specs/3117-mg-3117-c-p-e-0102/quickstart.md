# Quickstart: MG-3117

Build mg_qt_tests, midigenesis_ws and midigenesis_studio_core, then:
`ctest --preset agent-ninja-release -R "^cli\.mg3117\.open_pipe$"`

Expected: 1 test, passed after about 32 seconds.
