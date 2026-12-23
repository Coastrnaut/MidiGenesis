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

## R-4 Readers

| Reader | Today | After |
|---|---|---|
| src/composer/album_findings.cpp:129 | findings for `verdict == "flagged"` | the same test: worth-a-look pairs give none (FR-003) |
| src/analysis/album/album_duplicate_controls.cpp:262 | baseline over `verdict == "clear"` | unchanged (pairs without flags) |
| album_duplicate_controls.cpp:196, :316 | caught when flags are not empty | unchanged |
| src/composer/autonomous_album.cpp:254 | embeds the JSON | embeds /2 |
| scripts/experiments/e32/analysis.py | calls `album duplicates`, reads no verdict word (grep) | unchanged |
| src/orchestration/autonomy/autonomy_faults.cpp:528 | fault `auto.album.duplicate` for `verdict == "flagged"` | the same test: no fault (and no repair) for worth-a-look pairs |
| tools/evidence/entries/e31.cpp:301 | `duplicate_flags` counts `verdict == "flagged"` | the same test: a new run counts only flagged pairs; research is told (recorded E31 results stay) |
| tests/evidence/entries/e32/*.json, m9 help.json | recorded runs | unchanged (recorded results stay) |
| tests/fixtures/album_duplicates/album-dup-report.txt + checksum | the recorded report of the guard test album | re-recorded (tests/README.md:90) |
