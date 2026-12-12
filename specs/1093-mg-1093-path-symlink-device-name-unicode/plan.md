# Implementation Plan: Path, link, device-name and Unicode tests

**Branch**: `round8/mg-1062-1093-faults` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Six new cases of MG-1092's `reliability` family in one new source `tests/reliability/paths/rel_paths.cpp`, linked into
the same `reliability_check` program (which then also links the Qt-free `mg_mcp`). The fault map's row F40-17 becomes
covered and R8F40-AC04 joins the map check's required ids. No product change; findings go to the evidence file for F08.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang compile it)
**Primary Dependencies**: `mg_core` (`mg::isInsideDir`, `exporter::safeFileName`, `ws::validateArchiveEntryName`,
`platform::saveAtomic`/`readLimited`, `saveProject`/`loadProject`), `mg_mcp` (`mcp::WorkspaceSessions`), the test harness
**Storage**: the case's TEMP folder under `<build>/test-temp/` only
**Testing**: CTest through `mg_param_tests`; skip code 3 registered as `SKIP_RETURN_CODE`
**Target Platform**: Windows x64 of record; Linux/macOS informative
**Constraints**: no privilege, registry or machine-wide change; links only inside TEMP; ASCII test names
**Scale/Scope**: 6 cases, >= 20 containment rows, 4 link rows, 4 root entries, ~60 device rows, >= 8 Unicode names

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: C++/CMake. |
| II Offline, deterministic | Pass: no network; fixed tables. |
| III Modular engines | Pass: `mg_mcp` is Qt-free and already linked by core-runner tests (MG-361). |
| V Test-first | Pass: hand-written expected tables. |
| VI Honest quality | Pass: skipped is CTest "not run", findings are listed, never silently passed. |

Post-design re-check: Pass.

## Project Structure

```text
tests/reliability/paths/rel_paths.cpp   # paths_contain, paths_links, paths_root, paths_device_names,
                                        # paths_unicode, paths_unicode_cut (new)
tests/reliability/rel_support.h         # declarations of the six entry points (edit)
tests/reliability/reliability_check.cpp # dispatch the six modes (edit)
tests/reliability/CMakeLists.txt        # add the source, link mg_mcp, add the cases, SKIP_RETURN_CODE 3 (edit)
tests/reliability/fault-map.tsv         # F40-17 covered, F40-18 junction gap (edit)
tests/reliability/rel_fault_map.cpp     # R8F40-AC04 required (edit)
```

## Design

1. **paths_contain**: real folders `<tmp>/root/a/b`, `<tmp>/outside`, `<tmp>/Root2`; rows (path, folder, rule,
   expected, windowsOnly) for: the folder itself; `root/a/../x`; `root/a/../../outside/x`; `root/./a`; `root/../root/a`;
   trailing separator on folder and on path; `root` vs `rootx` (prefix by characters, not components); letter case: on folders that do not exist (so canonical
   resolution keeps the spelling) `nx/alpha/x` against `nx/Alpha` is outside under the exact rule and inside under the
   case-insensitive rule; on an existing folder `ROOT/a` against `root` is inside on Windows (the file system resolves
   the stored spelling) and outside on a case-sensitive file system, a platform-specific row whose expectation the case decides by probing
   whether the file system treats two spellings of a test file as one;
   relative forms against the current folder; a not-yet-existing deep path; Windows-only `root\a`, `root/a\..\..\outside`.
2. **paths_links**: try `create_directory_symlink(<tmp>/outside, <tmp>/root/escape)`; on error print
   `SKIPPED: <error>` and exit 3. Rows: `root/escape/song.mid` outside; `root/inner -> root/a` inside; chain
   `root/c1 -> root/c2 -> outside` outside; dangling `root/dead -> <tmp>/missing` outside or not-found, no crash.
3. **paths_root**: `<tmp>/root/song.mgl` (valid MGL from `modelExamples()`), `<tmp>/above.mgl`,
   `<tmp>/outside/far.mgl`; links `root/linkdir -> outside` and `root/linkfile.mgl -> outside/far.mgl` (skipped rows
   when links fail; then exit 3 after the non-link checks pass); `WorkspaceSessions::create({root})`, `openSession`,
   `listProjects`: names == {"song.mgl"}; also `create` with a root of `<tmp>/root/../root` lists the same; a relative
   root, a UNC root (Windows; refused before any access), the drive root of TEMP and a missing root are each refused
   `mcp.workspace.bad_root`.
4. **paths_device_names**: table rows {name, documentedExport, documentedImport}; export rule: the result's base (up to
   the first '.') upper-cased is not a reserved name and contains no `\/:*?"<>|`; import rule: `ws.archive.path` for
   documented rows; undocumented rows print `FINDING <rule> <name> <outcome>`; count findings; also print rows where
   the two rules disagree (export renames a name the import accepts, or vice versa) as `FINDING shared_rule ...`.
5. **paths_unicode**: names: NFC `caf\u00e9`, NFD `cafe\u0301`, CJK, Cyrillic, emoji, RLM + Latin, Hangul jamo
   combining, Devanagari; each saved as `<name>.mid` with `saveAtomic` and read with `readLimited` (bytes equal), two
   as `.mgproj` via `saveProject`/`loadProject`, each as `<name>.mgl` in `<tmp>/uroot`; the MCP listing returns every
   `.mgl` name byte for byte (or, on a normalizing file system, the stored name is reported).
6. **paths_unicode_cut**: names of 50 x 2-byte, 50 x 3-byte, 30 x 4-byte characters, plus mixed; `safeFileName`;
   checks: size <= 100 (fail otherwise), valid UTF-8 (finding otherwise, printed with the cut position).
7. Skip handling: `rel_support.h` `skip()` already sets the state; the dispatcher returns 3; CMake sets
   `SKIP_RETURN_CODE 3` on every case (also MG-1092's `process_tree`).

## Complexity Tracking

None.
