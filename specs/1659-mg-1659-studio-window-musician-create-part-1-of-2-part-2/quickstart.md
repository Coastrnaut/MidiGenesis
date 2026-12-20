# Quickstart: Exclusive solo

Build `mg_studio_tests`, then run (offscreen):
`ctest --preset agent-ninja-release -R "backlog\.cap_0237\.ac02|test_track_mixer" --timeout 900`.
Expected: pass. Manual: in the studio's Track mixer solo two tracks, select a third, press "Solo only this track",
then Undo once; the earlier two are soloed again.
