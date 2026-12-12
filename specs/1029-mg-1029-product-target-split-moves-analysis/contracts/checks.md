# Contract: MG-1029 checks

## tests/governance/r8/module_edges.cmake (CTest governance.r8_module_edges, governance.r8_module_edges_selftest)

```text
cmake -DROOT=<repo> [-DTABLE=<tsv>] -P tests/governance/r8/module_edges.cmake
cmake -DSELF_TEST=ON -DWORK=<folder> -P tests/governance/r8/module_edges.cmake
```
- Subsystems: the folders of `src/` that build product code plus their `include/midigenesis/<s>/` headers.
- Edge: a file of subsystem A with `#include <midigenesis/B/...>` or `"midigenesis/B/..."`, B != A.
- Fail: an edge missing from TABLE (`module edges: NEW <A> -> <B> (<file>)`); a TABLE row with no file left is
  reported `module edges: GONE <A> -> <B>` (warning line, not a failure, so removing a dependency never blocks).
- Pass: `module edges: OK <n> edges, <c> cycles recorded`.
- Self-test: planted tree with a recorded edge, a new edge (must fail) and a removed edge (must warn); prints
  `module edges self-test: OK (3 cases)`.

## tests/governance/r8/source_paths.cmake (CTest governance.r8_source_paths, governance.r8_source_paths_selftest)

```text
cmake -DROOT=<repo> [-DALLOW=<tsv>] -P tests/governance/r8/source_paths.cmake
cmake -DSELF_TEST=ON -DWORK=<folder> -P tests/governance/r8/source_paths.cmake
```
- Scans `cmake/`, `tools/`, `tests/`, `scripts/`, `.github/` and every `CMakeLists.txt` (text files) for
  `src/(analysis|ai|midi|export)/` references ending in `.cpp`, `.h` or containing `*`.
- Fail: a literal path that does not exist, or a glob that matches no file, not in ALLOW:
  `source paths: STALE <file>:<line> <reference>`.
- Pass: `source paths: OK <n> references, <a> allowed`.
- Self-test: planted tree with an existing path (pass), a missing path (fail), an empty glob (fail) and an allowed
  missing path (pass); prints `source paths self-test: OK (4 cases)`.

Both: LABELS governance, TIMEOUT 300, registered in `tests/repo_check/batches/r8-g7.cmake`, judged by exit code.

## Unchanged public contract

Public headers, CLI commands and exit codes, MCP tool names, MGL grammar, project format: unchanged (AC06).
