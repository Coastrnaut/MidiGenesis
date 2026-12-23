# Quickstart: MG-3946

Combined build of MG-3940..3946 (configure first; new test file): through the build token, `-j 5`, targets
`test_album_range_playback` and `test_album_panel`. Run offscreen through the test token:
`ctest --preset agent-ninja-release -R "^(test_album_range_playback|test_album_panel)$" --timeout 900`

Expected: the rows equal the core report entry by entry; selecting a row loads the core excerpt, plays from 0 and stops
at the range length; with the device check reporting no output nothing is loaded and the refusal words are shown; the
existing album panel test passes unchanged.
