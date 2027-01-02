# Quickstart: MG-4951

1. Build `mg_studio_tests`; run `ctest -R test_resume_choice` with `QT_QPA_PLATFORM=offscreen`. Expected: passed.
2. Apply `C:/GIT/MidiGenesis-tmp/spec-handover/planted-mg4951-uncertain-counted.patch`, build, run again. Expected: `countsWhatContinues`
   and `resumeSendsNothingAgain` fail. Revert.
