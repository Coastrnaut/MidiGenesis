# Converge: MG-3457 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (1, low).

A removal with no product behaviour: there is no CLI, MCP or studio caller to trace, by design. The reader repeated the
searches of evidence/search.md on the copy at 8d6b3e0d23 (file names *commit*map*, *sha*map*, *rp-187*, *rp187*; the words
commit map / commit_map in src, tools, tests, cmake, scripts, .github and CMakeLists.txt).

| Item | Caller (product path) | Registered gate test | Promise text checked | Gap |
|------|-----------------------|----------------------|----------------------|-----|
| FR-001 | n/a (evidence) | n/a | - | none: evidence/search.md lists searches, scope and counts |
| FR-002 | n/a | n/a | - | none: no map on disk at 8d6b3e0d23 (only this spec folder matches the name search) |
| FR-003 | n/a | n/a | - | none: no mention names a map file (only hit outside specs: generated backlog row tests/resources/generated/engineering/backlog/backlog.md:2433, a title) |
| FR-004 | n/a | n/a | - | none: docs/lab/engineering/rounds/round6/id-map.json unchanged between db4cb7b6b and 8d6b3e0d23 |
| SC-001 | n/a | none registered | - | low: 0 maps and 0 readers today, but no gate test keeps it so (one-time proof) |
| SC-002 | n/a | none registered | - | (same as SC-001) |

Money/privacy/lost work: none.
