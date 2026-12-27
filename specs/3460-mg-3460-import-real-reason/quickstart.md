# Quickstart: MG-3460

After a Release build (agent-ninja-release), from the slot root:

```text
set QT_QPA_PLATFORM=offscreen
ctest --preset agent-ninja-release -R "mg_3460|mg_1604|develop_idea" --timeout 900
```

Expected: `backlog.mg_3460.import_message_gives_real_reason` passes: the status bar shows `midi.smpte_division` and
`midi.unsupported_format` for the two refused files with code `import.refused`, a text file still says "is not a standard
MIDI file" (`import.not_midi`), and the song hash is unchanged after each.
