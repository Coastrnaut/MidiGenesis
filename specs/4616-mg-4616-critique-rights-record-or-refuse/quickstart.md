# Quickstart: check MG-4616

1. Release build of the branch in a build slot.
2. `ctest --preset agent-ninja-release -R "critique_local" -j 8`.
3. Expected: the confirmed run writes one line to send-rights.jsonl beside the scratch consent store before the stand-in's request (read when
   the connection arrives); a directory named send-rights.jsonl gives `send.rights_record_failed` and zero requests.
4. Plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4616-no-record.patch (the `appendSongRecord` call removed): the record case turns
   red; the write-after-send and error-ignored plants are in tasks T006, each with its log.
