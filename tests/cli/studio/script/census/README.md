# Kill-census scripts (MG-697, R6-070)

What this is: one hand-written studio script per fixture song, used by the kill-census script test.
How to run it: nothing to run here; the studio script tests read these files (run with `ctest --preset
windows-msvc-release`).

One authored script per R6-004 song (`tests/fixtures/r6/main/songs/main-NN.mgl`), written by hand for
`cli.r6_studio_script_kill_census` and the script tests: five lines (read the head, lock a bar region, add a note,
lock a second region, add a second note), each writing line chained to the previous line's revision with
`{"$ref": "N.revision"}`. File parameters are relative to this folder (the tests run with it as working directory).
Bars, pitches and velocities differ per song. No copied music; offline.
