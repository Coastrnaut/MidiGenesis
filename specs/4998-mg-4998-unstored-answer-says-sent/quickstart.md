# Quickstart: MG-4998

1. Build `test_mg4400_earlier_answers_listed` (Release, Ninja preset).
2. `ctest -R "mg4400" --timeout 900` with `QT_QPA_PLATFORM=offscreen`.
3. Expected: the slot `firstStoreFails` shows "1 request was sent to the AI and may be charged" and never "Not created",
   with the model asked once; the slot `offlineStoreFails` shows "Not created: " as before.
4. Plants in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4998/` turn these slots red.
