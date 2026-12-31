# Quickstart: MG-4885

1. Build the targets (through the build token): `mg_core_tests`.
2. Run `ctest --preset agent-ninja-release -R "^backlog\.cap_0087\.ac01"` (quick pool).
3. Expected: `factory_reply_recovery_check: OK`. Part 4 prints nothing on success; each FAIL line names the case
   (two reply-N files, reply.txt only, unsaved receipt, status before reopening, no kept text).
4. Plants in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4885/ each turn one check red (see tasks.md).
