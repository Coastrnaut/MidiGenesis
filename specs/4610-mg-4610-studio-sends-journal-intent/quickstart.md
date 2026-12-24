# Quickstart: check MG-4610

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "journal_intent|request_journal|provider_budget|recovery" -j 8` with QT_QPA_PLATFORM=offscreen.
3. Expected: the intent exists before the stand-in sees the request; after the kill case, reopen lists it uncertain and the stand-in
   gets no second request.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4610-no-intent.patch (recordIntent skipped): the FR-007 test turns red.
