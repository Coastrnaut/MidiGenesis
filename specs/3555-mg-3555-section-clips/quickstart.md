# Quickstart: Section clips by command and in the window

1. `midigenesis midi-export song.mgproj --preview --clips all` lists the clips.
2. `midigenesis midi-export song.mgproj --dir out --clips "chorus 2,hook=3-4"` writes two clip folders.
3. `ctest -R "cli.midi_export.clips|cli.studio_export_production|test_production_midi|test_export_assistant"` covers commands and window.

The tests are written and not run in this build phase.
