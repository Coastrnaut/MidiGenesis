# Contract: mg_repo_check stats-entry-parity

    mg_repo_check stats-entry-parity [--root DIR] [--self-test]

Record tests/governance/repo_structure/stats_entry_parity.tsv: `#` comments, header `entry	methods	uncovered`, one row
per entry file that names a validated id (entry = file stem upper-cased, e.g. E02), ids sorted and joined with `;`,
`-` when none uncovered. Defects: entry-record, entry-unknown, entry-stale, entry-duplicate, retired-early. Exit 0 OK,
1 defects, 2 unreadable input.
