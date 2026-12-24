# MG-1167 (refactor group F09): the size report lists the longest C++ and CMake files and functions; no quota.
# governance.size_report runs it on the tracked files and passes whenever the report is written (build folder
# reports/size-report.md; the last report is tools/repo_check/data/size-report.tsv, refreshed only with --write).
# governance.size_report_fixtures runs its planted trees (an 81-line function, known totals, a shrunk function with a
# last report, a 10,000-line function) and compares each report byte for byte.
mg_add_repo_check(NAME governance.size_report CHECK size-report
    ARGS --out "${CMAKE_BINARY_DIR}/reports/size-report.md"
    PASS_REGULAR_EXPRESSION "size-report: written ")
mg_add_repo_check(NAME governance.size_report_fixtures CHECK size-report ARGS --self-test
    PASS_REGULAR_EXPRESSION "size-report self-test: OK")
