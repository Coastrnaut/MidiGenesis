# Cleanup brief | 12 December 2026

Main `a1369a447` contains **28,872 in-scope paths, 234,276,871 bytes**. Proposed post-X06 target after approved retirements: **28,528 paths, 230,877,969 bytes** on the same boundary. This budgets only the 344 retirement proposals. Merges and trims earn credit after measurement; a migrated reader or replacement document may offset savings. Main has received no audit edits.

| Area | Keep | Trim | Merge | Delete¹ | Blocked | MB² |
|---|---:|---:|---:|---:|---:|---:|
| tests | 7862 | 0 | 35 | 0 | 878 | 65.63 |
| specs | 0 | 0 | 0 | 0 | 14318 | 52.64 |
| paper | 4 | 0 | 0 | 0 | 570 | 29.79 |
| engineering | 1478 | 1 | 3 | 284 | 128 | 25.91 |
| src | 996 | 0 | 0 | 0 | 6 | 13.83 |
| research-review-audit | 633 | 0 | 0 | 31 | 6 | 13.02 |
| .autonomy | 0 | 0 | 0 | 0 | 4 | 10.31 |
| other lab | 211 | 0 | 37 | 29 | 77 | 9.79 |
| tools | 440 | 2 | 0 | 0 | 4 | 7.31 |
| include | 547 | 0 | 0 | 0 | 3 | 2.61 |
| scripts | 1 | 0 | 0 | 0 | 71 | 1.41 |
| other docs | 57 | 0 | 2 | 0 | 18 | 0.78 |
| cmake | 50 | 0 | 0 | 0 | 0 | 0.46 |
| resources | 23 | 0 | 0 | 0 | 1 | 0.30 |
| .claude | 21 | 0 | 0 | 0 | 0 | 0.16 |
| (root) | 6 | 0 | 0 | 0 | 2 | 0.12 |
| .specify | 19 | 0 | 0 | 0 | 2 | 0.10 |
| .github | 6 | 0 | 0 | 0 | 0 | 0.10 |
| examples | 4 | 0 | 0 | 0 | 0 | 0.00 |
| plugins | 2 | 0 | 0 | 0 | 0 | 0.00 |
| **All** | 12360 | 3 | 77 | 344 | 16088 | 234.28 |

¹ Kept in git history; each row needs reader migration and approval. ² Decimal MB. Paper, engineering, research-review-audit and other lab are subdivisions of docs/lab. Protected holdout paths were excluded before enumeration and have no rows.

### Lead queue

| Rank | Area and time | Existing feature and acceptance for this batch |
|---:|---|---|
| 1 | Lab docs · 2 h | MG-1099: compare the four RP-177 theme inputs against opportunities.md:3–4; list unique facts, consumers and merge destinations. Research signs off. |
| 2 | Other docs · 2 h | MG-1100: assign docs/README.md guide links a maintained destination. MG-1113 migrates readers. Under MG-1125 take one approved wave after X06; keep generated backlinks and verify all links. |
| 3 | Tools/CMake · 2 h | MG-1013: isolate one tools/test option boundary; default configured targets and flags must compare equal (spec SC-001). |
| 4 | Scripts · 2 h | MG-1082 then MG-1084: trace one legacy experiment wrapper to its replacement; demonstrate command, output and exit-code parity before retirement. Protect registered entry points. |
| 5 | Tests · 2 h | MG-1163: compare one group of byte-identical fixtures from the TSV; identify separate test consumers and mutation expectations. Consolidate only where isolation and relevant assertions survive. |
| 6 | Source · 3 h | MG-1026 FR-004: replace one private SHA-256 implementation in shot_util.cpp or ux_inventory.cpp; compare published vectors and screenshot/inventory output bytes. |
| 7 | Historical specs · 1 h | MG-1086/MG-1180: proposal only. Verify exact revision, path, bytes and migrated readers on one candidate. Signed retirement waves wait for X06. |

Lead uses full Spec Kit flow, one area per branch and the batch gate. Record identical-scope path/byte totals before and after merge. Research reviews every research-owned change. Check QUIET before acquiring the build token; run governance/docs CTest only through the token.

**Evidence and limits.** Read all 27,751 distinct permitted Git blobs and checked both ledgers (3,446 MG, 771 RP). The compressed TSV contains one path per row. Its reader column gives a tracked textual reference where one was resolved (15,713 paths), otherwise a labelled reader role. Text references can be historical. Dynamic readers, meaningful differences between similar tests, and the semantics of binary media require batch verification. Keep is the conservative default. MG-1099's earlier proposal and protection rules, exact blob duplicates, and targeted source inspection supply the recommendations. This was a programmatic full-content scan with selective close reading.

**Backlog.** pending-queue.tsv is a dispatch proposal for every pending MG, including owner-start work. Ready cleanup items and their dependency chains lead. Remaining ready work is grouped by integrity/privacy, song workflow, export/playback, tooling, measurement and platform; direct dependents and numeric ID break ties. Recorded pending predecessors precede dependents. Start conditions, three blocked features and non-ledger gates still apply. Lead owns all ledger changes.

For subsequent 1–3 hour batches, take at most six candidate paths from one directory, one owner and one disposition, in TSV order. Map documentation merges to MG-1100/MG-1113, approved retirements to MG-1125, and fixture comparisons to MG-1163. Stop at the timebox if even one reader remains unresolved. Coordinate with the active research branches before dispatch. A concrete retention check is tests/oracles/theory/rules.cpp:23, which cites r8-key-profile-sources.md as an oracle source.
