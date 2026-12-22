# Quickstart: MG-2722

Build mg_core_tests through the build token, then run `ctest --preset agent-ninja-release -R "^backlog\.r8_449\."`.
Expected: ac03 (mode fallback line in the song.mid report), ac04 (mark on bundle MIDI and score), ac05 (key trust and
bad-note warnings with planted contrasts) and ac06 (plan fields kept) pass.
