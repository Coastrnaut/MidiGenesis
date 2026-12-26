# Quickstart: MG-4839

1. `ctest -R "^mgl\.mg4839_marks\."`: three cases green.
2. `midigenesis mgl compile plan.mgl --out song.mid` with two marks in the plan: one note `mgl.compile.mark_only`, exit code 0, and the same MIDI file as without the marks.
3. `midigenesis mgl coverage`: the five rows of [contracts/mark-text.md](contracts/mark-text.md).

Planted faults: the table in [spec.md](spec.md); patches in `C:/GIT/MidiGenesis-tmp/w-4837/plants/`.
