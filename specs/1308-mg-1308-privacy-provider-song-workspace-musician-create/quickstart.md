# Quickstart: MG-1308

Build `mg_qt_tests`, then `ctest --preset agent-ninja-release -R "backlog\.cap_0022\.|test_workspace_portable_transcripts"`.
Expected: pass.

## Result (2026-12-19, slot-7, Release, agent-ninja preset)

| Test | Result |
|------|--------|
| backlog.cap_0022.ac01_import_archive_locked_transcript | Passed (0.29 s) |
| test_workspace_portable_transcripts (MG-355) | Passed (0.53 s) |

Real import: music plays (8 versions read; main MIDI holds 6 of 6 notes, identical bytes before and after), 3 of 3
wrong-passphrase opens refused with ws.transcript.decrypt, sealed state unchanged, no plain text anywhere, original
key opens. Planted import without the transcript: reported missing.
