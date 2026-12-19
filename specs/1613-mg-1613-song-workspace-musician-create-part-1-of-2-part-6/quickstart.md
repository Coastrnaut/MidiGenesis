# Quickstart: Lyric prosody from the brief

Build `mg_core_tests` and run `ctest --preset agent-ninja-release -R ac06_lyric_prosody_from_brief`. Expected: pass; the
test parses planted lyrics, places them in 4/4, 3/4, 6/8 and 12/8, composes a song from a brief with a lyric (note count =
syllables, stresses on strong slots), and checks that a brief without a lyric composes the same song as before.
