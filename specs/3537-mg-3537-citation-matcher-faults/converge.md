# Converge, by an independent reader: MG-3537

2026-12-31, main ab934b665a. Source: C:/GIT/MidiGenesis-tmp/closeout/reads-494-c.md (sha256 5179fc3407). The table is the reader's, unchanged; the two rows marked "text" are closed by the sentences below it.

| Item | Checked today | Result |
|---|---|---|
| FR-001, SC-001 | `reread_audit.py selftest` on main: 9 of 9 PASS, rc 0. Old match_lines (8f50caf6a^) on the 4 fault cases: wrong 4 of 4 | met |
| FR-002, SC-002 | `oa.py selftest` on main: all PASS, rc 0. Old request() (10779d87b^), made-up key, stand-in service: 5 fault cases wrong, 2 unchanged cases right | met |
| FR-002, SC-003 | `integrate.py selftest`: 8 of 8 PASS, rc 0 (findings 4, 5a, 7). music_domain null: old generator rc 0, main's refuses with the named message. 111 link fields, 35 pairs in 26 reasons; the old report has neither section | met |
| FR-003, AC-2 | Old generator (9aa264845^) against main's, on the inputs of 306462d32 and of today's research/paper (ebd2f29c1b): evidence-register.json, claim-evidence-matrix.csv, bibliography.bib byte-identical, 392 of 501 counted | met |
| FR-004, SC-004 | Inputs of 306462d32: plain `cites` 20 of 20 and `counts` byte-identical, old against main's | met |
| FR-005 | scripts/experiments/citations.py is no part of the fix. Main holds research's files; only fef3fea377 (selftests) differs from 306462d32 | met |
| FR-006 | The selftests use a made-up key in a temporary folder; oa.py no longer opens the real key file | met |
| FR-007 | "contains 10779d87b, 8f50caf6a and 9aa264845": **none of the three is an ancestor of main.** Their content is, as ddff7ab72f, f107012380 and afe8185ba0 | text |
| FR-008, AC-1 | Findings 3, 5b, 6 and 9 are named in the spec, in no ledger note | text |

- FR-007: contained by content, as ddff7ab72f, f107012380, afe8185ba0 and e6679ee2e8 (note in spec.md).
- FR-008, AC-1: the ledger entry names findings 3, 5b, 6 and 9 as left with research (RP-735), and says how tool names (finding 1) and HTTP (finding 8) stand.

No task is appended: nothing remains to be built for this feature.
