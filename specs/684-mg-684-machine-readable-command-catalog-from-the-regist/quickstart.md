# Quickstart: validate the command catalog (MG-684)

Prerequisites: slot configured (`cmake --preset windows-msvc`), Release build.

1. Build: `cmd //c 'start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8 & call exit %^errorlevel%'`
2. Count: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_catalog_schema|cli\.r6_studio_help_json|governance\.r6_studio_catalog_docs|governance\.r6_studio_catalog_covers_entries|cli\.r6_studio_catalog_sufficiency)"` -> Total Tests: 5
3. Run them with `-j 8 --timeout 900`; expect all pass.
4. Manual look (Qt bin on PATH): `midigenesis_studio_core studio --help --json` prints the envelope with `command_count`
   equal to the number of registered commands.
5. After registering a new command: regenerate the page with
   `mg_core_tests r6_studio_catalog_check docs docs/cli/command-catalog.md --write` and re-run the five tests.
