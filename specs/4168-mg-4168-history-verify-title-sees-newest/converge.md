# Outside converge: MG-4168 (history verify --title sees the newest revision)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (13)
The code is built and reached from the `mg_evidence history verify` and `history prov` commands, and the feature's test `evidence.history_title` checks every case well. But that test (label `full`, like every `evidence.` test) did not run in gate 2, so no requirement has a passed gate test; only the old MG-2082 tamper test ran and passed.

Entry point: the `mg_evidence` command line (tools/evidence/main.cpp:21) -> command table tools/evidence/commands.cpp:41 `historyCommands()` -> tools/evidence/history.cpp:276-305 (`history verify` run :284-289, `history prov` run :296-305). Feature test: `evidence.history_title` (labels evidence, full, tier_gate) registered tests/evidence/CMakeLists.txt:757; not in gate2-results-02.tsv (did not run).

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 with --title, rows = the title's records plus every revision its pointer and trusted files name | history verify -> verifyHistory history.cpp:173-219 -> titleAnchors :116-139 (pointers revision/prior, trusted revision) | evidence.history_title (evidence, full, tier_gate): not run in the gate; body checks cases (a)-(g) at tests/evidence/history/test_history.cpp:315-344 | none | no gate test |
| FR-002 named id with no record: broken row `anchor_missing`, "named by <file> <field>" | verifyHistory history.cpp:185-189 | evidence.history_title: not run; :325-328, detail at :331 | "named by pointers/T.json revision"; checked by evidence.history_title :331 (not in gate) | no gate test |
| FR-003 broken named record: its problems plus `anchor` | history.cpp:197-200 | evidence.history_title: not run; case (a) :321-322, :333 | "named by ..."; checked by evidence.history_title :331 (not in gate) | no gate test |
| FR-004 named record of another title: `title_mismatch` | history.cpp:191-196 | evidence.history_title: not run; case (b) :323-324 | "holds title <X>; named by <file> <field>"; checked :331 (not in gate) | no gate test |
| FR-005 title file not a JSON object: row `anchor_unreadable`, failed | titleAnchors history.cpp:124-127; row :202-203 | evidence.history_title: not run; case (e) :329-330 | "the title file is not a JSON object"; checked :331 (not in gate) | no gate test |
| FR-006 prov refuses exit 5 `evidence.validation.history`, writes no file | history prov -> provDocument history.cpp:225-232 (refuses before reading rows) -> `--out` only after :301-303 | evidence.history_title: not run; :333-335 | "title T does not verify (N broken revisions); nothing exported" (history.cpp:229-231); only the code is checked, not the text | no gate test; text unchecked |
| FR-007 intact title and untitled runs byte-identical to before | verifyHistory skips intact named rows history.cpp:198 | backlog.cap_0484a.ac01_revision_history_tamper_evident (evidence, tier_gate, Passed): untitled checks and `--title 001` lists 3 rows (:175), not byte identity; byte identity in evidence.history_title :279, :291 (not run) | none | byte identity not in the gate |
| FR-008 unsafe title is a usage error before any read | requireSafeTitle history.cpp:141-147, called at :174 (verify) and :299 (prov) | evidence.history_title: not run; :349-354 | "--title is not a plain title name" (:146); only exit and code checked | no gate test; text unchecked |
| FR-009 read-only, no network, no provider | verifyHistory and titleAnchors only read (readStore, readJson) | evidence.history_title: not run; store snapshot equal :336 | none | no gate test |
| FR-010 one id-sorted list; counts count every row | std::map byId history.cpp:177, counts :205-213 | evidence.history_title: not run; counts only on the intact store :278 | none | no gate test; counts not checked on a broken case |
| SC-001 verify fails 5 of 5 planted cases, the present filter says verified | as FR-001..FR-005 | evidence.history_title: not run; :337-345 ("planted fault (the present filter): caught") | none | no gate test |
| SC-002 prov refuses 5 of 5, 0 files | as FR-006 | evidence.history_title: not run; :333-335 | none | no gate test |
| SC-003 MG-2082 tamper and prov tests unchanged; intact title byte-identical | as FR-007 | backlog.cap_0484a.ac01_revision_history_tamper_evident (Passed); evidence.history_prov (evidence, full, tier_gate) not run; byte identity not run | none | prov test and byte identity not in the gate |

## Gaps
- FR-001..FR-010, SC-001..SC-003 (all but the tamper half of SC-003): the only test of the change, `evidence.history_title`, has label `full` and did not run in gate 2 (T011).
- FR-006, FR-008: the refusal texts the person reads are not checked, only the exit and error code (T012).
- FR-010: counts are not checked on a broken case (T012).
