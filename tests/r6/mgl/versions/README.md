# MGL version corpus (MG-727, R6-171)

What this is: the frozen corpus of MGL plans behind the MGL versioning contract.
How to run it: nothing to run here; the MGL version corpus tests read it (run with `ctest --preset
windows-msvc-release`).

This is the frozen corpus behind the [MGL versioning contract](../../../../docs/mgl/grammar/versioning.md).

- `docs/` holds byte-exact copies of MGL plans (text and JSON). Each one comes from the repository history at the
  commit that introduced its schema revision, or from the R6-004 songs, or from round-1 legacy plans, or is a short
  example plan or future-version document. `manifest.json` records each copy's source commit and path.
- `manifest.json` lists every document with its file SHA-256 and expected outcome. It also holds the grammar revision
  records.
- `grammar/` holds the frozen grammar copy of each grammar revision.
- `version_checks.h` and `version_corpus.cpp` make up the Qt-free program `r6_mgl_versions` (mg_core only). It runs
  the tests `core.r6_mgl_version_corpus` and `core.r6_mgl_migration_registry`. Its `record` mode rewrites the
  expected outcomes after an intended change (see the contract's update procedure). No test runs `record`.

All files under `docs/` and `grammar/`, plus `manifest.json`, are stored without line-ending conversion
(`.gitattributes`). All plans are original MidiGenesis material (MIT), with no copied music.
