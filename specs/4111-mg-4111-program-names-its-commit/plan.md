# Implementation Plan: MG-4111 Every program names the commit it was built from

**Branch**: `fix/record-build-faults` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The commit moves out of the configure-time provenance header into a one-line header written at every build by a small CMake step, which rewrites it only when the value changes; only src/core/build_provenance.cpp includes it. `midigenesis --version` and `mg_evidence --version` print the commit; `mg_evidence --version --json` adds `sourceCommit`. A drop check script compares the programs of a drop folder with the folder's commit. A test exports a fixture song and searches the outputs for the commit.

## Technical Context

**Language/Version**: C++20, CMake 3.25+ scripts
**Primary Dependencies**:
- cmake/MidiGenesisBuildProvenance.cmake: `mg_capture_source_commit` (17-38), `mg_build_provenance_header` (85-125, writes `MG_BUILD_SOURCE_COMMIT` at line 118), script mode (127-133).
- src/CMakeLists.txt:109-116 (header, include folder, build_provenance.cpp properties).
- src/core/build_provenance.cpp:71-83 (`thisBuild`, `p.sourceCommit = MG_BUILD_SOURCE_COMMIT`), include/midigenesis/core/build_provenance.h.
- src/cli/version_cli.cpp:13-24; tools/evidence/cli.cpp:144-151 (`kToolVersion` stays as it is: reports quote it, e.g. tests/evidence/audit/audit.cmake:263).
- tests/scripts/r6_version_json_check.cpp (cli.r6_version_json; capture on a temporary repository, VJ-017..VJ-0xx at 321-360); tests/playback/CMakeLists.txt:82-83 (cli.version, prefix pattern), 106-120.
- cmake/drop_match.cmake (MG-3693): drop folder name rule `build-proto-<sha>`.
**Testing**: cli.r6_version_json (extended), cli.version (unchanged), new cli.commit_free_exports, new governance.drop_commit and governance.drop_commit_selftest.
**Constraints**: mg_core stays Qt-free; `MIDIGENESIS_VERSION`, `engineVersion` and `kToolVersion` unchanged; no golden or stored record changes; the metrics batch digest code unchanged and now fed the true commit with its `-dirty` part (lead and research, 2026-12-22); the `sourceCommit` field of `--version --json` keeps its name and format, because the registered run check compares it (run_experiment.py `VERSION_FIELDS`, runner_checks.cpp, selfcheck.cpp).

## Design

1. **Taking the commit at build time** (FR-001, FR-004). MidiGenesisBuildProvenance.cmake gets a second script mode: `-DMG_COMMIT_HEADER=<file>` with `-DMG_PROVENANCE_DIR=<source>` writes `#define MG_BUILD_SOURCE_COMMIT "<value>"` (one comment line and one define) and rewrites the file only when its bytes differ (read, compare, write). `mg_capture_source_commit` is used unchanged, so `unknown` covers no git, no repository and a failing git.
2. **The build step**. src/CMakeLists.txt: `add_custom_target(mg_build_commit COMMAND ${CMAKE_COMMAND} -DMG_PROVENANCE_DIR=${PROJECT_SOURCE_DIR} -DMG_COMMIT_HEADER=<gen>/midigenesis/build_commit.h -P cmake/MidiGenesisBuildProvenance.cmake BYPRODUCTS <gen>/midigenesis/build_commit.h VERBATIM)` and `add_dependencies(mg_core mg_build_commit)`. The same script runs once at configure so the header exists before the first build. Ninja marks byproducts of a custom target restat, so a build where the header kept its bytes compiles nothing. `MG_BUILD_SOURCE_COMMIT` leaves build_provenance_config.h; the configure message keeps naming the commit seen at configure.
3. **build_provenance.cpp** includes `midigenesis/build_commit.h`. BuildProvenance gets `std::string commitText() const`: `commit <first 10>` plus ` with changes` for `-dirty`, or `commit unknown`.
4. **Text forms** (FR-002, FR-003). version_cli.cpp prints `midigenesis <version> <commitText>`; tools/evidence/cli.cpp prints `<kToolVersion> <commitText>` and adds `sourceCommit` to the JSON result.
5. **Drop check** (FR-006). New cmake/drop_commit.cmake: `-DDROP=<folder> [-DCOMMIT=<sha>]`. Commit from `-DCOMMIT` or the folder name (`build-proto-<7+ hex>`), else exit 3. Reads `bin/<p>` (with the platform's program suffix) for p in midigenesis, midigenesis_ws, midigenesis_ws_mcp, mg_evidence; a missing one is skipped and named, none found is exit 3. Each found program: `--version --json`, `sourceCommit` (midigenesis, ws, ws_mcp: top level; mg_evidence: `result.sourceCommit`). Match: starts with the folder commit (case-insensitive) and is 40 hex without `-dirty`. Prints `drop-commit: match <n> programs` or `drop-commit: differs` with one line per program `<p>: names <value>, folder <commit>`; exit 0/1/3. A function `drop_commit_compare(<folder commit> <program commit> <out>)` holds the rule; `-DSELFTEST=ON` plants it (other commit, `-dirty`, `unknown`, upper case, a 7-character folder commit, a commit shorter than the folder's).
6. **Export test** (FR-005, AC-3). New tests/cli/commit_free_exports.cmake: exports tests/fixtures/musicxml/tempo_key_changes.mgproj with `export --no-audio`, writes its MGL text with `mgl decompile --notes`, lets `generate --project` write a song file (.mgproj), and runs `analyze --all` on the project; reads `--version --json`; searches every output file (hex of bytes) for the 40- and 10-character commit, the manifest searched with its `build` member and `environment.toolchain.sourceCommit` removed; then plants the commit into a copy of the MIDI file, of the MGL text and of the song file and requires the search to find each. With `unknown` the search uses a fixed 40-hex stand-in, so the planted case still runs; the real search is then named as skipped.
7. **Version test** (US1). r6_version_json_check.cpp: on its temporary repository, the header mode writes the clean commit, keeps the file's bytes and time on a second run, writes the new commit after a second commit, `-dirty` after a change, `unknown` outside git; `midigenesis --version` text matches `^midigenesis \S+ commit ([0-9a-f]{10}( with changes)?|unknown)$` and agrees with its JSON `sourceCommit`; the same for `mg_evidence` when given.
8. **Drop test** (US3). tests/governance/drop_commit_test.cmake: plants a folder `bin/` with copies of the built midigenesis and mg_evidence (both Qt-free) named `build-proto-0000000000` (exit 1, both named), named after the build's own commit (exit 0 when the build is clean; exit 1 naming `-dirty` when not; `unknown` named), a folder `drop-without-commit` (exit 3), an empty `bin/` (exit 3).

## Constitution Check

- Qt-free core: build_provenance.cpp stays in mg_core; no new link. PASS
- Offline: only local git and local programs. PASS
- Planted faults for every rule (Principle V). PASS
- Stored records and goldens unchanged (VI/VII); the metrics digest code unchanged, described, and fed the true commit (research: no registered study compares it between builds); `sourceCommit` name and format unchanged for the registered run check. PASS

## Project Structure

```text
cmake/MidiGenesisBuildProvenance.cmake     header mode
cmake/drop_commit.cmake                    new: drop check and self-test
src/CMakeLists.txt                         build step
src/core/build_provenance.cpp, include/midigenesis/core/build_provenance.h
src/cli/version_cli.cpp, tools/evidence/cli.cpp
tests/scripts/r6_version_json_check.cpp    extended
tests/cli/commit_free_exports.cmake        new
tests/governance/drop_commit_test.cmake    new
tests/playback/CMakeLists.txt, tests/governance/CMakeLists.txt, tests/gate_scope.cmake, tests/r6/end_user_paths/honesty-reasons.json
```

## Complexity Tracking

None.
