# Contract: MG-1006 subcommands

```
mg_repo_check loc-census   [--files LIST] --classes TSV --out DIR
mg_repo_check regex-census [--files LIST] --purposes TSV --out DIR
mg_repo_check dep-graph    --compile-commands FILE [--census TSV] [--changed PATH ...] [--source-root DIR]
                           [--build-root DIR] --out DIR
mg_repo_check read-trace   [--trace FILE ...] [--strace READER=FILE ...] [--reader NAME=SRC[;SRC...] ...] --out DIR
<each> --self-test         -> "<name> self-test: OK (<n> cases)"
```
Exit: 0 OK; 1 defects (unknown class; stale purpose row); 2 input error. Final stdout lines: `loc census: OK
files=N`, `regex census: OK patterns=N`, `dep graph: OK units=N verdict=<v>`, `read trace: OK reads=N`.
dep-graph prints one `affected-object <output>` line per affected unit (sorted) for the driver comparison.

CTest (tests/repo_check/batches/r8-g2.cmake): `governance.r8_loc_census`, `governance.r8_loc_census_selftest`,
`governance.r8_regex_census`, `governance.r8_regex_census_selftest`, `governance.r8_dep_graph_selftest`,
`governance.r8_dep_graph_fixture` (driver tests/governance/r8/dep_graph.cmake, skipped without Ninja),
`governance.r8_read_trace_selftest`, `governance.r8_read_trace_fixture` (driver tests/governance/r8/read_trace.cmake).
