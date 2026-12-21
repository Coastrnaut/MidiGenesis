# Quickstart (MG-2870)

Build `mg_qt_tests` (or the target of the new check) and `midigenesis_ws`; run `ctest -R "^cli\.(studio_song_launch|r6_studio_song)$"`.
Expected: both pass; nothing is sent (mock scripts only).
