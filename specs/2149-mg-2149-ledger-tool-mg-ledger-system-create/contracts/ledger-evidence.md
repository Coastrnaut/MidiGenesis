# Contract: research-records --part ledger, evidence pointers (MG-2149)

    mg_repo_check research-records --part ledger [--ledger FILE] [--root DIR]
    mg_repo_check research-records --self-test

New failure lines (exit 1, listed with every other failure):

    <item>: evidence pointer "<word>" is absolute
    <item>: evidence pointer "<word>" is written with a backslash
    <item>: evidence pointer "<word>" is outside the repository
    <item>: evidence pointer "<word>" is line 0

Unchanged: `<item>: unknown status "<text>"` for any status that is not exactly pending, in_progress, done or superseded.

New line on success, directly before `research ledger: OK, ...`:

    research ledger evidence: <n> entries, <p> with a pointer (<f> paths, <c> commits), <t> text only

CTest: `backlog.cap_0517.ac01_add_checker_research_ledger` runs `--self-test` and passes on
`research-records self-test: OK`.
