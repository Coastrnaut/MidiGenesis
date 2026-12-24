# Quickstart: check MG-4608

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "archive_open_report|ws_restore|workspace_restore" -j 8`
3. Expected on Windows: the two-transcript archive reports "protected, cannot be opened here: 1"; JSON `archive_open_report` agrees.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4608-no-cipher.patch (drop the cipher argument): on Windows only the new restore test turns red (this plant is Windows-only; see spec SC-003); the other plants are in tasks T012.
