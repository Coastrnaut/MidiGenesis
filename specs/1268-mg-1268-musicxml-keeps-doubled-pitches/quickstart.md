# Quickstart: doubled pitches

Build Release through the build token, then run
`ctest --preset agent-ninja-release -R "core\.musicxml_voices|core\.r6_export_drop_report|cli\.r6_export_report"`.
Expect `musicxml_voices_check: OK` with the doubling cases: 2 C4 notes across two parts; 2 C4 notes in voices 1 and 2
of one part; 3 C4 notes in voices 1-3; no `duplicate_pitch` item.
