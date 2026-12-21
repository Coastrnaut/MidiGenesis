# MG-2799 (extends MG-905): stats.py retirement tied to parity coverage of the methods each C++ entry uses
# (tools/repo_check/checks/stats_entry_parity.cpp). ac01 runs the planted cases; ac02 checks the real record
# tests/governance/repo_structure/stats_entry_parity.tsv.
mg_add_repo_check(NAME backlog.r8_526.ac01 CHECK stats-entry-parity ARGS --self-test
    PASS_REGULAR_EXPRESSION "stats-entry-parity self-test: OK")
mg_add_repo_check(NAME backlog.r8_526.ac02 CHECK stats-entry-parity
    PASS_REGULAR_EXPRESSION "stats entry parity: OK")
