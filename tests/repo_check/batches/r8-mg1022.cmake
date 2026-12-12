# Round 8 MG-1022 (F07-4, round8/mg-1022-1027): the studio research readers name no docs/ path (R8F07-AC04 part). One
# batch file per feature, globbed by tests/repo_check/CMakeLists.txt, so no shared registration list is edited.
mg_add_repo_check(NAME governance.r8_reader_docs_reads CHECK docs-reads
    PASS_REGULAR_EXPRESSION "docs reads: [0-9]+ files, 0 docs literals \\(7 readers, [1-9][0-9]* under tools/evidence/kit\\)")
mg_add_repo_check(NAME governance.r8_reader_docs_reads_selftest CHECK docs-reads ARGS --self-test
    PASS_REGULAR_EXPRESSION "docs-reads self-test: OK")
