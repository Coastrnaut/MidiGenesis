# Quickstart: Comp parts from several draft takes

Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R ac04_comp_takes_then_accept`. Expected: pass; the test
comps three planted takes, edits a note, checks that accept is refused before an audition and after a later edit, then
accepts and reads one stored version equal to the comp with the edit.
