# Quickstart: check MG-4609

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "workspace_cleanup_text|workspace_storage_budget|studio_storage" -j 8`.
3. Expected: cleanup removes the candidate's version, branch and content-only blob; the guide's new sentences are found; the old
   phrases are not.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4609-nothing-deleted.patch (":146 back to 'nothing is ever deleted'"): the
   check turns red and no other test; the other plants (another page, branch kept, OK printed early) are in tasks T008, each with its log.
