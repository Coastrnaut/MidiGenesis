# MG-1122 (F43-D7): research's second map (files outside docs/lab/paper). No engineering code reads a merged, moved or
# retired map path from the working tree; repointed readers read byte-unchanged copies under tests/ (reader-table.tsv in
# the spec folder); the protected set (spec FR-006) keeps its bytes. The self-test plants an open read, a changed fixture,
# a stale reader row, a changed protected file and a refused protected row.
mg_add_repo_check(NAME governance.r8_research_map_readers CHECK research-map-readers
    PASS_REGULAR_EXPRESSION "research-map-readers: 557 rows \\(493 searched\\), 16 protected, 484 without readers, [0-9]+ listed, [0-9]+ pins, [0-9]+ cite-only, 0 defects")
mg_add_repo_check(NAME governance.r8_research_map_readers_selftest CHECK research-map-readers ARGS --self-test
    PASS_REGULAR_EXPRESSION "research-map-readers self-test: OK")
