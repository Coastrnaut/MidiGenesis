# Quickstart: MG-4846

1. Build `midigenesis` and `mg_core_tests`.
2. `ctest -R "^cli\.second_file_first_back_"`: four tests, one for each command. Each prints `second_file_first_back: OK`.
3. By hand: put text into `old.mgchart`, make a folder `r.json`, run `midigenesis chart-import song.mid --out old.mgchart --report r.json`.
   Expected: exit 6, `old.mgchart` unchanged, the message ends `no file was changed (old.mgchart, r.json)`.
4. Each plant `C:/GIT/MidiGenesis-tmp/w-4754/P4846-*.patch` turns the test of its command red and no other.
