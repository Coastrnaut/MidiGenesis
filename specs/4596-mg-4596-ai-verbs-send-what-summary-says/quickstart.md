# Quickstart: check MG-4596

Prerequisite: a Release build of the branch in a build slot (`agent-ninja-release`), offscreen Qt.

1. `ctest --preset agent-ninja-release -R "ai_verbs|api_verb_route|privacy" -j 8`
2. Expected: the new route tests find neither "Winter Letters" nor "Anna's bass" in the captured outbound text with both settings off,
   and find both with both settings on; the summary test finds no "Not sent" statement that the text contradicts.
3. Plant (outside the repository, C:/GIT/MidiGenesis-tmp/spec-handover/planted-4596-title-left.patch): leave the title in the song
   text. T003, T004 and the FR-008 test (T008) turn red and no other; the other plants and their expected red tests are listed in
   spec SC-003 and tasks T015.
