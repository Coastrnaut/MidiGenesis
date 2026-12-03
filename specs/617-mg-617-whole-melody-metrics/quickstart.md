# Quickstart: Whole-melody metrics

1. Build: `cmake --build --preset windows-msvc-release -j 16`.
2. Tests: `ctest --preset windows-msvc-release -R "analysis|mgl" -j 16`.
3. Reference: compile `docs/lab/songs2/neosoul_slow_hours_H.mgl --seed 1 --project X.mgproj` into a scratch folder,
   run `python -I docs/lab/songs2/melody.py X.mgproj VOX_VERSE VOX_CHORUS` and `midigenesis analyze X.mgproj`;
   stepwise, interval entropy and range usage agree within 0.02 and `melodySource.kind` is `lead`.
4. Write a plan with `TRACK VOX { ROLE LEAD; THEME VERSE_TUNE; IN CHORUS { THEME CHORUS_TUNE } }`; `mgl format` keeps
   the IN block; changing CHORUS_TUNE changes the melody metrics.
