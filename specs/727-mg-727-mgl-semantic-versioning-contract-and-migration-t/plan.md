# Implementation Plan: MGL semantic versioning contract and migration test corpus

**Branch**: `feat/mg-691-album-export-commands` (slot 8 feature group) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)
**Input**: MG-727 (R6-171), docs/lab/round6/prompts.md#r6-171, preamble S3.

## Summary

Write the MGL version contract (docs/mgl/grammar/versioning.md), freeze a corpus of historical and current MGL documents
with recorded outcomes (tests/r6/mgl/versions/), and add three checks: a Qt-free core test that replays the corpus
through the existing parser, migration registry and compiler (`core.r6_mgl_version_corpus`), a Qt-free core test of the
registry chain and of "no silent migration" (`core.r6_mgl_migration_registry`), and a repository check subcommand
`mgl-grammar-diff` of mg_repo_check that classifies grammar changes and enforces the revision bump
(`governance.r6_mgl_grammar_diff`). No product code changes.

## Technical Context

- **Language**: C++20 (MSVC), CMake/CTest. The prompt's "Python diff tool" is replaced by a C++ mg_repo_check
  subcommand: owner rule 2026-12-04/05 (tooling is C++ and CMake; Python only in scripts/experiments) and the prompt's
  own file list (tools/repo_check/checks/mgl_grammar_diff.cpp). Reversible lead decision.
- **Dependencies**: mg_core (mgl parser, fromJson, migrateJson, compile; midi writeSmf/compositionToSmf; sha256Hex);
  mg_repo_check helpers (readJson, Reporter, TempTree, Cases).
- **Testing**: mg_core_tests runner (Qt-free programs, `mg_test_program`), mg_add_repo_check for the governance test
  plus a parity record (tests/repo_check/parity/mg-727.json) so governance.r6_repo_check_batch_parity accepts it.
- **Constraints**: no change under src/ or include/; offline; corpus files byte-identical to their sources.
- **Scale**: 18 corpus documents, one grammar revision (1), schema revision 3, major version 1.

## Design

1. **Corpus** (tests/r6/mgl/versions/): `docs/<id>.<mgl|json>` copied with `git show <commit>:<path>`; `manifest.json`
   lists entries (data-model.md) and the grammar revision records. Sources: revision 1 at e45221709 (two corpus songs,
   one exercise, the formatter reference plan, an MGL 1 JSON plan, two round-1 legacy plans), revision 2 at d18cb523e
   (one corpus song, docs/samples/morning_canon.mgl, one plan built around the README `IN CHORUS { THEME ... }`
   example), revision 3 at 0d10e3065 (one corpus song, one plan built around the `FOLLOW HARMONY ... SNAP` example),
   current at HEAD (R6-004 songs main-01 and main-02), future (synthetic `MGL 2` text and JSON `mgl_version` 2).
2. **Outcome** per document: text is parsed with parseText; JSON goes through migrateJson then fromJson. Accepted
   documents compile with seed 1 and are written with SMF export version 3 (the current default); the SHA-256 of the
   bytes is recorded. Error-severity codes are recorded (empty for accepted); warnings are not recorded.
3. **Core program** tests/r6/mgl/versions/version_corpus.cpp (mg_core only) with modes `corpus <dir>`,
   `registry <dir> <versioning.md>` and `record <dir>` (rewrites the expect blocks of manifest.json from the current
   build; the update procedure of versioning.md; never run by a test). Shared checking code in
   tests/r6/mgl/versions/version_checks.h so both tests run planted cases against in-memory copies.
4. **Grammar diff** tools/repo_check/checks/mgl_grammar_diff.cpp: `classify(old, new)` returns classified changes per
   FR-006 (alternatives split at top-level `|`; an alternative counts as extended when removing its top-level `[ ]`/`{ }`
   groups gives an old alternative and every old group is kept). Run mode: reads the manifest's `grammar` records,
   compares the committed grammar with the frozen copy of its revision, re-classifies consecutive frozen copies.
   `--old A --new B` prints the classification. Self-test: planted cases in a TempTree.
5. **Contract** docs/mgl/grammar/versioning.md: rules, registry table, corpus table, update procedure, known breaks
   (none).

## Constitution Check

- Qt-free core untouched; the new core program links mg_core only. PASS
- Tooling is C++/CMake; no new Python. PASS
- Offline, 0 USD, no provider. PASS
- Historical fixture hashes preserved (corpus copies are new files; no existing pin changes); new SHA-256 literals are
  classified in tests/fixtures/pins-manifest.json. PASS
- Test-first: tests registered and red before the corpus and the check exist. PASS

## Project Structure

```text
docs/mgl/grammar/versioning.md
tests/r6/mgl/versions/{manifest.json, README.md, docs/*, grammar/mgl-1.r1.grammar.json, version_checks.h,
                       version_corpus.cpp}
tools/repo_check/checks/mgl_grammar_diff.cpp
tests/repo_check/batches/mg-727.cmake, tests/repo_check/parity/mg-727.json
tests/core/CMakeLists.txt (two add_test), tests/fixtures/pins-manifest.json (rule), .gitattributes (binary-exact corpus)
```

## Known issues

- Migration of a round-1 plan reports its steps only in MigrationResult.applied; the CLI prints a note only when a
  field is dropped. The corpus test treats the recorded step list as the migration note (spec US3). A visible CLI note
  for every applied step is a product change outside this feature's boundary; reported as a follow-up.
