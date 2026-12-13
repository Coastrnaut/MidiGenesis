# Quickstart: loop audition

1. `midigenesis render song.mgproj --out loop.wav --loop-bars 9-12 --passes 3`: bar 8 is heard once, bars 9 to 12 three times.
2. Add `--transpose 3`: bars 9 to 12 sound three semitones higher; the project file is unchanged.

Test: `core.loop_region.lead_in_first_pass_and_transpose` (written, not run in this build phase).
