# Quickstart: check MG-4292

From the shared build (resume-2100.md, Tests from the shared build), with the drop that holds this branch:

    ctest -N -R "^test_mg4292_|^core\.mg4292\.|^cli\.mg4292\.|^mcp\.mg4292\."

The four tests (names in tasks.md) must be listed, then run with the same regex. Expected: each prints its OK line.

By hand: open a song in the studio, mute a part with notes, File > Export bundle: the status bar message ends with
"track N 'Name' is muted in the song but is in the MIDI files with its K notes, so it plays there". Unmute it and export
again: the message is the one of before.

Planted faults: `git apply C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-<group>.patch` on the branch, rebuild the
group's target, run its test: it fails. `git apply -R` restores it.
