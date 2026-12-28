# Quickstart: check MG-5234

From the slot's root, through the build and test tokens:

1. Build `midigenesis_studio`, `mg_qt_tests`, `mg_studio_tests`, `mg_repo_check`.
2. `ctest -R "^(build\.studio_own_profile|test_studio_profile|test_studio_own_profile)$"`: the guard, the unit and the proof.
   These never start the real program.
3. Only when step 2 is green: `ctest -R "^studio\.startup"`: the real program, always with an own profile.
4. Look at the result: `<build>/tests/qt/studio_startup_own_profile/` holds the settings, the recent songs and the data
   folder of the start.

Expected: all green; the guard names the number of starts.
