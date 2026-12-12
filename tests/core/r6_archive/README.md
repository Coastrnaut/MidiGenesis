# MG-676 (R6-023) archive data-only renders

What this is: the tests of the data-only renders inside a portable archive.
How to run it: build the Release preset and run `ctest --preset windows-msvc-release`; the two tests are named below.

`core.r6_archive_data_only` and `core.r6_archive_cross_version` check the data-only renders of a portable archive
(`renders/<revision-id>.mid`, `renders/<revision-id>.notes.json`, `renders/index.json`; contract:
specs/676-mg-676-archive-data-only-renders-and-cross-version-fixt/contracts/archive-renders.md).

| File | Role |
|---|---|
| `r6_archive_checks.h` | Shared checks and the independent SMF reader (no MidiGenesis code parses the MIDI oracle). |
| `r6_archive_check.cpp` | Qt-free program (mg_core_tests), registered when the build has no Qt (core-only presets). |
| `r6_archive_sqlite_check.cpp` | Full-build program (mg_qt_tests): the Qt-free checks plus real SQLite exports with renders on and off, inspection and import, and the re-render of the committed fixture's archived snapshot. |
| `archive_replace_check.cpp` | Full-build program (MG-1282): `core.archive_replace_existing` (a failed replace keeps the old archive and gives the system's reason; without replace, a file that appears just before the last step is kept) and `core.archive_manifest_not_saved` (the old export manifest is removed when the new one was not saved; a folder that could not be flushed is only a warning). |

The committed fixture lives in `tests/fixtures/r6/archive/` (see its README for the commands that wrote it). Both
tests pass with `r6_archive_check: OK`; a core-only build prints that scenario 2.3 (project store) is skipped.
