# Quickstart (MG-2204)

1. Build: `cmake --build --preset agent-ninja-release --target midigenesis_ws mg_core_tests` (through the build token).
2. Run: `ctest --preset agent-ninja-release -R "^(core\.album_cues|backlog\.cap_0563\.)"`.
3. By hand on a project with an album of two or more songs:
   - `midigenesis_ws studio album cue-sheet --project P --out OUT --gap 3 --json`: rows in album order, start 0, last gap 0.
   - `midigenesis_ws studio album transition --project P --from 1 --out OUT --tail 10 --head 10 --wav --json`: a MIDI file and a WAV;
     `transition.second_part_starts_at` is 10 + 3 = 13 seconds when song 1 is longer than 10 seconds.
Expected: both commands exit 0; repeated runs give the same bytes; the album and songs are unchanged.

## Results 2026-12-21 (slot 5, Windows, Release, agent-ninja-release)

- Passed: core.album_cues, backlog.cap_0563.ac01_album_cue_sheet_and_transition_preview (with the inside-project refusal case); interface index 0 defects; test honesty OK.
