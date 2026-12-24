# Research: MG-4196

## R-1 Which flags count

- Decision: interval flags (whole, span) and onset whole flags make a pair flagged; contour flags alone make it worth a
  look.
- Rationale: research found 36 of the 37 flags without a shared passage come only from contour. Onset spans never flag
  (album_duplicates.cpp thresholds: span none). Literal reading of AC-1.
- Alternatives: contour plus matching rhythm in the same span counts as flagged (needs a new threshold and data research
  has not given; rejected for now, reversible).

## R-2 Why a bent reprise is not masked

- Decision: add a bent use built on the detector's fragmented occurrences.
- Rationale: FOLLOW HARMONY (src/mgl/theme_follow.cpp, snap) moves strong-beat notes that are no chord tone onto the
  nearest chord tone and keeps the rhythm. The development detector then finds only the longest run of exact intervals
  ("fragmented", metric_development.cpp:385-400), and the mask skips fragmented occurrences (album_duplicates.cpp:146).
- The occurrence gives track, voice, start tick, form and transposition (album_motif_map.h AlbumMotifOccurrence) but not
  where in the motif the fragment starts; the guard tries each alignment of the fragment's first note with a motif note.

## R-3 Nearest chord tone distance

- Decision: at most 2 semitones.
- Rationale: in triads and seventh chords the gap between neighbouring chord tones is at most 5 semitones, so the nearest
  chord tone is at most 2 away.

## R-4 Readers (lead ruling 2026-12-22: `verdict` keeps its meaning; the level is a new field)

| Reader | Today | After |
|---|---|---|
| src/composer/album_findings.cpp:129 | findings for `verdict == "flagged"` | the same findings and count; a worth-a-look pair's statement says "worth a look" |
| src/analysis/album/album_duplicate_controls.cpp:196, :262, :316 | flags non-empty / `verdict == "clear"` | unchanged |
| src/orchestration/autonomy/autonomy_faults.cpp:528 | fault for `verdict == "flagged"` | unchanged (a worth-a-look pair is still repaired) |
| tools/evidence/entries/e31.cpp:301 | `duplicate_flags` counts `verdict == "flagged"` | not touched; same count |
| src/composer/autonomous_album.cpp:254 | embeds the JSON | embeds it with the new keys where they apply |
| scripts/experiments/e32/analysis.py | calls `album duplicates`, reads no verdict word | unchanged |
| tests/evidence/entries/e31, e32, m9 help.json | recorded runs | unchanged |
| tests/fixtures/album_duplicates/album-dup-report.txt + checksum | the recorded report of the guard test album | unchanged bytes (no contour-only pair there) |

## Places

- The guard masks every declared use except fragmented ones: src/analysis/album/album_duplicates.cpp:146.
- The guard's own test album: tests/fixtures/album_duplicates/album-dup-report.txt, its Windows checksum in r6_album_duplicates.cmake.
