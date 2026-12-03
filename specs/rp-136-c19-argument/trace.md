# Statement trace: C19 node (RP-136), 2026-12-03

Snapshot: `docs/lab/paper/claim-evidence-matrix.csv` as of Phase B start (12 C19 rows; 11 counted True, Foscarin et al.
partial, False). Links merged by RP-110..RP-113 are not in the matrix and are used only when marked provisional.

## Strongest counterargument (T005)

Rule: the entry that would defeat the most reasons if true. The `counterarguments.md` C19 lead entry (false assurance)
reaches R2 (no ground truth, corpus-relative) and R4 (a clean screen read as originality), and undercuts the claim's
practical use. The per-reason contrary entries reach one reason each (after-the-fact diff: R1; licence metadata
wrong: R3). Chosen: false assurance, conceded (lead: "concede honestly").

## Trace

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| 1 | Claim | Provenance and screening support auditable overlap-risk assessment, not proof of originality, lawful use or quality | `lit/C19.json` revised_claim; R1-R4 below; counterarguments.md C19 | counted links + register |
| 2 | Warrant | Provenance traces how results were derived | matrix C19-R1 Miles2007the, Missier2016provenance (True) | counted, indirect |
| 3 | Warrant | Similarity flags overlap with known material | matrix C19-R2 Yin2022measuring, Malandrino2022an, Velardo2016symbolic (True) | counted, direct |
| 4 | Warrant | Verified licence metadata documents reference origins | matrix C19-R3 Gebru2021datasheets, Longpre2024a, Agnew2025sound (True); "verified" from C19-R3 contrary (counterarguments.md) | counted |
| 5 | Warrant | Novelty differs from value | matrix C19-R4 Ritchie2007some, Peeperkorn2024is, Madison2017repeated (True) | counted |
| 6 | Warrant | R1 and R3 make the record auditable; R2 signals risk; R2 with R4 bars reading clean screens as originality or merit | inference over rows 2-5; Velardo pp. 79-80 (no ground truth, counted) | joint entailment |
| 7 | Qualifiers | R1 has no direct support (scientific workflows only) | matrix C19-R1: both counted rows indirect; `no_direct_search` (RP-110) | counted + search record |
| 8 | Qualifiers | The music-score diff is not provenance | matrix Foscarin2019a partial, False; review-round2 C19 note | register (reviewer) |
| 9 | Qualifiers | Licensing evidence is dataset-level | matrix C19-R3 rows (dataset audits and documentation framework) | counted |
| 10 | Qualifiers | Screening error is untested | preregistration.json deferred arm "originality screening error rates (RQ19)" | prereg record |
| 11 | Qualifiers | No legal, originality or aesthetic judgement is claimed | preregistration.json scope (no aesthetic or legal-originality endpoints); FR-012 | prereg record |
| 12 | Counterargument | False assurance: corpus-relative originality, no ground truth, distinctiveness and access | counterarguments.md C19 strongest counterargument | register |
| 13 | Response | A clean screen shows nothing beyond its references and detector; a flag proves no copying | counterarguments.md C19 (conceded); C19-R2 contrary Velardo (bearing) | register |
| 14 | Response | Similarity validity is bounded | Velardo2016symbolic pp. 79-80 (counted); Flexer 2014 contrary (merged by RP-111, provisional, awaiting re-review; not sole support) | counted + provisional |
| 15 | Response | A screen reported with references, detector and error remains an auditable risk signal | rows 3 and 6; Malandrino et al. report false positives and negatives (counted) | counted |
| 16 | Response | Provenance and licence records need no similarity | rows 2 and 4 (R1 and R3 evidence does not use similarity) | counted |
| 17 | Experiments | No X measures screening error (RQ19 deferred) | experiments.md (X1-X7 scope); preregistration.json deferred arm | experiment record |
| 18 | Experiments | X1 byte-identical regeneration 72/72, 60/60 | experiments.md X1 | experiment result |
| 19 | Experiments | X4 stale, locked and invalid edits refused 80/80 each | experiments.md X4 table | experiment result |
| 20 | Experiments | They bear only on R1's premise: regenerable outputs, validated edits | X1 and X4 scope notes (one machine; sequential; no crash recovery) | experiment scope |
| 21 | Edges | Depends on C09, audit trail of in-workspace changes only (confirmed) | argument-nodes/C09.md edge "supports C19's audit trail for in-workspace changes only"; lead decision 3 | node + lead |
| 22 | Edges | Related to C13, both limit conclusions (confirmed) | argument-map.md "C13 and C19 set what may not be concluded" | map |
| 23 | Edges | Related to C20 (proposed): per-work provenance beside pinned artifacts | lead decision 3 ("related to (proposed)"); C09 node edge to C20 auditability | proposed |
| 24 | Edges | Related to C18 (proposed): C18-R4 screens within albums | argument-nodes/C18.md warrant R4 and edge "depends on C19"; lead decision 3 | proposed |

Untraced statements: 0. Provisional links used: 1 (Flexer 2014, alongside counted Velardo et al.). Circular edge
justifications: 0 (no edge is justified by C19's own claim).

## Evidence state (counted N + merged pending M)

| Reason | Counted (direct) | Merged pending | Feature |
|---|---|---|---|
| C19-R1 | 2 (0) | 2 links (0 direct) | RP-110 |
| C19-R2 | 3 (3) | 1 link (direct) + 2 contrary (direct, audio) | RP-111 |
| C19-R3 | 3 (1) | 2 links (0 direct) | RP-112 |
| C19-R4 | 3 (2) | 3 links (3 direct) | RP-113 |

The R4 warrant does not say "not a monotonic proxy": the inverted-U links are merged, not counted (spec edge case).

## Edge status wording (T017)

FR-013 asks for "confirmed" or "flagged for the lead". The lead's Phase B decision 3 (2026-12-03) set the C20 and C18
edges to "related to (proposed)" and allowed the C09 edge only when scoped to the audit trail of in-workspace changes,
matching C09's own node. The node follows the lead decision; "proposed" stands in for "flagged for the lead".
