# Quickstart: MG-4876

1. Build `midigenesis`, `mg_core_tests`, `test_recovery_messages`.
2. `ctest -R "^(export\.bundle_safety|cli\.output_never_input|core\.r6_studio_export_manifest|test_recovery_messages)$"`, offscreen. The names to look for are the lines
   `replace_keeps_*`, `replace_system_files`, `own_file_*` of `export.bundle_safety` and the slot `otherFilesInBundle`.
3. By hand: `midigenesis export song.mgproj --dir . --name Song --no-audio`, put `vocal.wav` into `Song`, run it again with `--replace`.
   Expected: exit 6, `vocal.wav` named, the folder unchanged. Move the file away and run it again: exit 0.
4. The plants `C:/GIT/MidiGenesis-tmp/w-4754/P4876-*.patch` turn these tests red (tasks.md names which).
