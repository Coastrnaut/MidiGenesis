# Contract: oracle independence guard extensions (cmake/OracleIndependence.cmake)

New defect lines (same `oracle independence: <target>: <text>` form):

| Rule | Applies to | Defect text |
|---|---|---|
| (a) header name | every oracle source folder | `source <file> includes forbidden product header name <name>` |
| (b) shared constant | strict folders | `source <file> shares constant <literal> with product file <path> (not on constants.txt)` |
| (c) authorship record | strict folders | `strict folder <dir> has no PROTOCOL.md` or `PROTOCOL.md in <dir> lacks <field>` |

Strict folder: path ends in `tests/oracles/stats_methods` or `tests/oracles/theory`, or lies under
`tests/oracles/planted/strict_`. The product file list for (b) is fixed per strict folder kind (statistics now;
theory added by MG-1049).

Planted targets (list `planted`, EXCLUDE_FROM_ALL, never built):

| Target | Folder | Expected defect |
|---|---|---|
| mg_oracle_planted_link (existing) | planted/ | links product library mg_core |
| mg_oracle_planted_include (existing) | planted/include_case | product include dir + header |
| empty list (existing) | - | empty target list |
| mg_oracle_planted_header_name | planted/strict_header | forbidden product header name portable_math.h |
| mg_oracle_planted_constant | planted/strict_constant | shares constant ... with product file ... |
| mg_oracle_planted_no_protocol | planted/strict_noprotocol | has no PROTOCOL.md |

`OracleIndependenceTest.cmake` requires `target=mg_oracle_stats_methods` in the real list and ends with
`oracle independence test: real list clean, 6/6 planted cases detected` (the PASS_REGULAR_EXPRESSION in
tests/oracles/CMakeLists.txt changes from 3/3 to 6/6).
