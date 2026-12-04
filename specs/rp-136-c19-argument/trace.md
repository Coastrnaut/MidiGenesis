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
| 17 | Experiments | No experiment measures screening error (RQ19 deferred) (sentence restored in the node 2026-12-03, checklist review) | experiments.md §1 Blocked arms ("the deferred RQ09, RQ10, RQ19 tests"); no X1-X7 section scores the screen; preregistration.json deferred arm | experiment record |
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

## Red team RP-156 revision (2026-12-03, T018-T021)

Strongest counterargument now the RP-156 one (LLM-imported material), which reaches all four reasons; the earlier false-assurance entry is subsumed (lit/C19.json counterargument). Claim adopts the RP-156 proposed wording, adapted (wording_log; claim-level redteam_response CL-01..CL-04).

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| R1 | Claim | Deterministic part auditable; near-literal overlap flagged at an unmeasured error rate; misses LLM-imported material; licence fields an unverified user declaration; not proof of originality, lawful use or quality | lit/C19.json revised_claim; R1-R4 revised_text | counted links + red-team record |
| R2 | Warrant | Provenance traces recorded steps | matrix C19-R1 Miles2007the (counted, indirect) | counted |
| R3 | Warrant | Similarity flags near-literal overlap with stated references | matrix C19-R2 Yin2022measuring (counted, direct) | counted |
| R4 | Warrant | Licence record documents only the user's declaration (conceded) | matrix C19-R3 Longpre2024a (counted; main finding contrary); MidiGenesis records a user-declared licence (R3 must_answer) | counted + concession |
| R5 | Warrant | Novelty differs from merit; R4 bars merit, R2 bars originality | matrix C19-R4 Madison2017repeated (counted, direct); RP-156 R4 must_answer | counted |
| R6 | Qualifiers | Largest symbolic test 30/40 at an in-sample cutoff | Yuan et al. 2023, C19-R2 contrary (merged redteam-RP-156) | provisional (pending re-review), not sole support for any warrant |
| R7 | Counterargument | Provenance cannot see, attribution cannot recover LLM-imported material | Li et al. 2025, Cooper et al. 2025, C19-R1 contrary (merged redteam-RP-156) | provisional (pending re-review); red-team record |
| R8 | Response | Conceded; overlap-risk assessment awaits RQ19 | preregistration.json deferred arm (RQ19) | prereg record |
| R9 | Experiments | X1 72/72, 60/60; X4 80/80 each | experiments.md X1, X4 (unchanged) | experiment result |
| R10 | Edges | Unchanged statuses (C09, C13 confirmed; C20, C18 proposed) | rows 21-24 above | unchanged |

Node words (excluding heading and Check line, wc): 270 (limit 275). Untraced statements: 0. Provisional items marked "(pending re-review)": Yuan et al.; Li et al.; Cooper et al.

Evidence state after RP-156: C19-R1 counted 2 (0 direct), merged pending 2 links + 3 contrary; C19-R2 counted 3 (3 direct), merged pending 1 link + 5 contrary; C19-R3 counted 3 (1 direct), merged pending 2 links + 3 contrary; C19-R4 counted 3 (1 direct after Ritchie relabel), merged pending 4 links + 2 contrary.

## Review-round3-C19 revision (2026-12-03, T022-T024)

Claim adopts the review's proposed wording (lit/C19.json revised_claim; wording_log; claim-level review_response).
Counts per review-round3-C19: C19-R1 3 counted / 0 direct; C19-R2 2 / 2; C19-R3 4 / 1; C19-R4 6 / 4, plus Pichot et
al. (indirect) once its review sets a verdict (cache_source_url now recorded). Morreale et al. and Deng et al. moved to
C19-R2 contrary; Velardo et al. and Stober and Dornis partial; Ritchie and Foscarin et al. indirect.

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| Q1 | Claim | Deterministic part auditable; library screen of a track's top line against an approved reference set at an unmeasured error rate; misses LLM-imported material; labels checked only for form; no proof of originality, lawful use or quality | lit/C19.json revised_claim; R1-R4 revised_text; review-round3-C19 claim_wording | counted links + code |
| Q2 | Warrant | Recorded lineage can be queried and compared | matrix C19-R1 Miles2007the (counted, indirect); Souza et al. (counted) | counted |
| Q3 | Warrant | Similarity flags near-literal overlap with stated references | matrix C19-R2 Yin2022measuring (counted, direct) | counted |
| Q4 | Warrant | Licence and provenance labels are user declarations checked only for form (conceded) | src/analysis/analysis.cpp:615-619 (ReferenceCorpus::add checks 'original' or 'approved:*', stores only the fingerprint); include/midigenesis/analysis/analysis.h:78-86; src/analysis/diversity.cpp:40-42, 101-103; src/workspace/archive.cpp:50-53; src/export/package.cpp:47-50 | code |
| Q5 | Warrant | Audits find published licence metadata mostly missing or wrong | matrix C19-R3 Longpre2024a (counted) | counted |
| Q6 | Warrant | Novelty differs from merit | matrix C19-R4 Madison2017repeated (counted, direct) | counted |
| Q7 | Qualifiers | An independent symbolic test 30/40 at an in-sample cutoff | Yuan et al. 2023, C19-R2 contrary, reviewed in review-round3-C19 | contrary (reviewed), not sole support |
| Q8 | Qualifiers | No shipped GUI/CLI/MCP path runs the screen; compares each track's top line; transposed caught, re-rhythmed or re-harmonised not | src/analysis/analysis.cpp:598-640 (6-grams of pitch interval and duration-ratio class; top line per onset); screenOriginality callers tests/unit/test_analysis.cpp:245,250 and tests/unit/test_diversity.cpp:212 only; src/evolution/diversity_search.cpp:219 (empty reference list) | code |
| Q9 | Counterargument | Provenance cannot see, attribution cannot recover LLM-imported material | Li et al. (arXiv v2), Cooper et al., C19-R1 contrary, reviewed in review-round3-C19 | contrary (reviewed); red-team record |
| Q10 | Response | Conceded: process record and screen design; overlap-risk awaits RQ19 ("reported with references, detector and threshold" dropped: OriginalityReport holds matches, maxOverlap, flagged and a disclaimer only, analysis.h:85) | preregistration.json deferred arm (RQ19); code | prereg record + code |
| Q11 | Experiments | X1 offline, fixed build, seed, one machine, 72/72 and 60/60; X4 80/80 per class; neither tests the screen | experiments.md X1, X4 | experiment result |
| Q12 | Edges | C09 scoped to in-workspace audit trail (lead decision 3); C13 related; C18, C20 proposed | rows 21-24 above; lead Phase B decision 3 | unchanged |

Node words (six fields, heading and Check line excluded, quickstart rule): 275 (limit 275). Untraced statements: 0.
No "(pending re-review)" markers remain: every merged work was reviewed in review-round3-C19.

## Review-round4-C19 revision (2026-12-03, T025)

Counts per review-round4-C19: C19-R1 3 / 0; C19-R2 2 / 2; C19-R3 4 / 1; C19-R4 7 / 4 (Pichot et al. now counted,
indirect). Word-neutral node fixes; node words 275 (limit 275).

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| Q2' | Warrant | Recorded lineage can be queried and compared (R1: Souza et al.) | matrix C19-R1 Souza et al. (doi:10.1002/cpe.6544, counted, indirect; backward and forward lineage queries); replaces Miles et al., a requirements analysis | counted |
| Q8' | Qualifiers | Compares each track's top line, catching transposed but not re-rhythmed or inner-voice copies | src/analysis/analysis.cpp:598-640 (top line per onset; 6-grams of clamped interval and log2 duration-ratio class); a re-harmonised melody stays caught while it is its track's top line | code |
| G1 | (gaps, not node) | X4 invalid class counts 56 exit-4 parameter refusals among 80 | experiments.md X4; lit/C19.json gaps | experiment result |

## Review-round5-C19 revision (2026-12-03, T030)

Counts unchanged: C19-R1 3 / 0; C19-R2 2 / 2; C19-R3 4 / 1; C19-R4 7 / 4. Word-neutral node edit (issue 6): +4 words in the
screen qualifier, offset by "at an in-sample cutoff" -> "in-sample" (-3) and "the library screen" -> "the screen" (-1);
node words 275 by quickstart Step 2 (limit 275).

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| Q7'' | Qualifiers | An independent symbolic test matched 30/40 court outcomes in-sample | Yuan et al. 2023, C19-R2 contrary (reviewed); cutoff fitted on the same cases | contrary (reviewed), not sole support |
| Q8'' | Qualifiers | No shipped GUI, CLI or MCP path runs the screen; it flags a track's top line sharing 35% of a reference's 6-grams, missing re-rhythmed, inner-voice or short copies | origin/main a3408665: src/analysis/analysis.cpp:628 (top note per onset), :635 (overlap = shared grams / reference's distinct grams), :640 (flag at >= threshold); include/midigenesis/analysis/analysis.h:86 (default 0.35); callers tests only (test_analysis.cpp:245,250; test_diversity.cpp:212) | code |

## Checklist-review node fixes (2026-12-03)

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| C1 | Experiments | No experiment measures screening error (RQ19 deferred) | row 17 (restored); experiments.md §1 Blocked arms | experiment record |
| C2 | Qualifiers | "Screening error is unmeasured" removed (the claim says "at an unmeasured error rate" and Experiments now says no experiment measures it) | node Claim; row C1 | word budget |

Node words: 272 (whitespace tokens of the six bulleted fields with their bold labels; heading and Check line
excluded; limit 275).

## Joining clause (RP-002 FR-002, checklist review 2026-12-03)

| # | Field | Statement | Source | Kind |
|---|---|---|---|---|
| J1 | Warrant | Jointly: R1-R2 supply record and screen, R3-R4 their limits | `lit/C19.json` revised_claim (record auditable, screen flags near-literal overlap; labels user declarations, no proof of originality, lawful use or quality); C19-R1..R4 revised_text | counted links + register |
| J2 | Qualifiers | "it flags top lines sharing 35% ..." (was "a track's top line"; the Claim keeps "a track's top line"; Q8'' source unchanged) | row Q8'' | word budget |
| J3 | Counterargument | Response "overlap-risk assessment awaits RQ19" (was "awaits measured screening error (RQ19)"; Experiments keeps "no experiment measures screening error (RQ19 deferred)") | row C1 | word budget |
| J4 | Experiments | "support only R1's premise, not the screen" (was "; neither tests the screen"; same content as Q11) | row Q11 | word budget |

Node words: 272 -> 275 (whitespace tokens of the six bulleted fields with their bold labels; heading and Check line
excluded; limit 275).

## Joining-clause review (independent reviewer, 2026-12-03)

| # | Field | Statement | Source | Class |
|---|---|---|---|---|
| J5 | Warrant | "Jointly, R1-R2 supply record and screen, which R3-R4 limit." replaces J1's telegraphic clause (same 9 words, same content) | as J1 | counted links + register |

Node words: 275 -> 275 (RP-002 rule).

## Edge status refresh (convergence T044, 2026-12-03)

| # | Field | Statement | Source | Class |
|---|---|---|---|---|
| E1 | Edges | "related to C13, C18 and C20 (C18, C20 reciprocated)": the C18 and C20 edges, "proposed" in rows 23, 24, R10 and Q12, are now reciprocated (non-inferential "relates to", RP-002 edge clarification) | argument-nodes/C18.md Edges "relates to C19"; argument-nodes/C20.md Edges "related to C19 (provenance)" and "Reciprocated: ... C19" | node (reciprocated) |
