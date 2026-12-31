# Quickstart: MG-4921

1. Build `midigenesis_ws`, `mg_qt_tests`, `test_ws_cli_backup`, `test_studio_backup`.
2. `ctest -R "^(core\.r6_archive|backlog\.r8_372|cli\.archive_deep_path|backlog\.mg_4921|backlog\.cap_0232|test_studio_backup)"`, offscreen.
3. By hand: a song folder with `main` and 69 more branches, each with a change; `midigenesis_ws export DIR --out song.mgarchive`. Expected: 6 branches named, `main` not among them. `midigenesis_ws check-archive
   song.mgarchive`: exit 0, the same 6 names in the first line. `restore` returns all 70 branches.
4. The plants `C:/GIT/MidiGenesis-tmp/w-4754/P4921-*.patch` turn the tests red.
