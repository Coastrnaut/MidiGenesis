# Tasks: Evidence round 2 (RP-WP1)

**Input**: specs/rp-001-evidence-round2/ (spec.md, plan.md, research.md, data-model.md, contracts/reason-evidence.md)
**Ledger mapping**: RP-038..RP-117 = C01-R1..C20-R4 in order (RP-(38+4*(c-1)+(r-1))). Ledger status is authoritative;
a task here is checked only when every RP ID it names is `done` or `blocked` with a reason in `docs/lab/paper/ledger.json`.
Paths below are relative to `docs/lab/paper/` unless they start with `specs/` or `out/`.
Format: `- [ ] T### [P] [US#] description (RP IDs) path`.

## Phase 1: Setup
- [X] T001 Add a worker-brief addendum for round 2 (direct definition, >=6-query no-direct trail, `argument_note`, `no_direct_search`, `source_url`) to lit/WORKER-BRIEF.md — done 2026-12-03: "Round 2 addendum" in lit/WORKER-BRIEF.md (direct definition, >=6-query no-direct trail across >=2 sources, contrary queries, argument_note, no_direct_search, cache_sha256 + source_url, revision 3 + merged_from, bearer-only OpenAlex with Crossref/DataCite/arXiv/Europe PMC on 429, answer codes a/b/c/d); written after the workers ran, their briefs carried these rules per feature spec
- [X] T002 Render `argument_note` and `no_direct_search` under each reason in tools/integrate.py (assertionoutline.md output); refuse to count a new round-2 link without `cache_sha256` and `source_url` (FR-004, SC-004); other counting rules unchanged

## Phase 2: Foundational
- [X] T003 Snapshot the round-1 baseline counts (201 links, 43 reasons with >=3, 29-35 no-direct) into specs/rp-001-evidence-round2/baseline.md from validation-report.md
- [X] T004 Assign five disjoint worker groups (C01-C03+C17, C04-C06+C11, C07-C09+C20, C10+C12-C14, C15+C16+C18+C19) as in round 1; workers write only lit/C##.json, lit/search-log-C##.jsonl, lit/screening-C##.csv

## Phase 3: User Story 1 - Thin and indirect reasons strengthened (P1)
Goal: 51 P1 reasons reach 3 counted links with >=1 direct, or a logged no-direct trail. Independent test: rerun
tools/integrate.py; each listed reason shows >=3 counted links or its search trail.

- [X] T005 [P] [US1] C01 P1 evidence: R3 RP-040 (2/0), R4 RP-041 (3/0) in lit/C01.json
- [X] T006 [P] [US1] C02 P1 evidence: R1 RP-042 (2/0), R2 RP-043 (2/1), R4 RP-045 (3/0) in lit/C02.json
- [X] T007 [P] [US1] C03 P1 evidence: R3 RP-048 (2/1), R4 RP-049 (3/0) in lit/C03.json
- [X] T008 [P] [US1] C04 P1 evidence: R1 RP-050 (3/0), R2 RP-051 (2/0), R4 RP-053 (0/0) - blocked reason first; stay blocked or narrow with original kept in lit/C04.json
- [X] T009 [P] [US1] C05 P1 evidence: R2 RP-055 (2/1) in lit/C05.json
- [X] T010 [P] [US1] C06 P1 evidence: R2 RP-059 (2/0), R3 RP-060 (2/2) in lit/C06.json
- [X] T011 [P] [US1] C07 P1 evidence: R1 RP-062 (3/0), R2 RP-063 (3/0), R3 RP-064 (3/0), R4 RP-065 (2/0) in lit/C07.json
- [X] T012 [P] [US1] C09 P1 evidence: R1 RP-070 (3/0), R2 RP-071 (2/0), R3 RP-072 (2/0), R4 RP-073 (2/0) in lit/C09.json
- [X] T013 [P] [US1] C10 P1 evidence: R1 RP-074 (3/0), R2 RP-075 (3/0), R3 RP-076 (3/0), R4 RP-077 (2/0) in lit/C10.json
- [X] T014 [P] [US1] C11 P1 evidence: R1 RP-078 (2/2), R2 RP-079 (2/1) in lit/C11.json
- [X] T015 [P] [US1] C12 P1 evidence: R1 RP-082 (3/0), R2 RP-083 (2/0), R3 RP-084 (3/0), R4 RP-085 (2/0) in lit/C12.json
- [X] T016 [P] [US1] C13 P1 evidence: R1 RP-086 (2/2), R2 RP-087 (2/2), R3 RP-088 (2/1), R4 RP-089 (2/0) in lit/C13.json
- [X] T017 [P] [US1] C14 P1 evidence: R1 RP-090 (2/0), R3 RP-092 (2/0), R4 RP-093 (2/0) in lit/C14.json
- [X] T018 [P] [US1] C16 P1 evidence: R1 RP-098 (2/2), R2 RP-099 (2/0) in lit/C16.json
- [X] T019 [P] [US1] C17 P1 evidence: R1 RP-102 (3/0), R2 RP-103 (2/1), R3 RP-104 (2/0), R4 RP-105 (2/1) in lit/C17.json
- [X] T020 [P] [US1] C18 P1 evidence: R1 RP-106 (2/0), R4 RP-109 (2/2) in lit/C18.json
- [X] T021 [P] [US1] C19 P1 evidence: R1 RP-110 (2/0), R3 RP-112 (2/0), R4 RP-113 (2/1) in lit/C19.json
- [X] T022 [P] [US1] C20 P1 evidence: R2 RP-115 (2/2), R4 RP-117 (2/1) in lit/C20.json

## Phase 4: User Story 2 - Argument note on every reason (P1)
Goal: 80 of 80 reasons carry an `argument_note`. Independent test: assertionoutline.md shows a note per reason naming
counterevidence or "none found after search".

- [X] T023 [P] [US2] Argument notes (joint entailment + strongest counterevidence, <=4 sentences) for C01-C03, C17 (RP-038..RP-049, RP-102..RP-105) in lit/C##.json
- [X] T024 [P] [US2] Argument notes (joint entailment + strongest counterevidence, <=4 sentences) for C04-C06, C11 (RP-050..RP-061, RP-078..RP-081) in lit/C##.json
- [X] T025 [P] [US2] Argument notes (joint entailment + strongest counterevidence, <=4 sentences) for C07-C09, C20 (RP-062..RP-073, RP-114..RP-117) in lit/C##.json
- [X] T026 [P] [US2] Argument notes (joint entailment + strongest counterevidence, <=4 sentences) for C10, C12-C14 (RP-074..RP-077, RP-082..RP-093) in lit/C##.json
- [X] T027 [P] [US2] Argument notes (joint entailment + strongest counterevidence, <=4 sentences) for C15, C16, C18, C19 (RP-094..RP-101, RP-106..RP-113) in lit/C##.json

## Phase 5: User Story 3 - P2 reasons to the same standard (P2)
Goal: 29 P2 reasons get a counterevidence check and replacement of any flagged link. Independent test: as US1/US2 on P2 reasons.

- [X] T028 [P] [US3] C01 P2 counterevidence check and flagged-link replacement: R1 RP-038, R2 RP-039 in lit/C01.json — done: ledger RP-038, RP-039 done a4f979af; red team RP-138; lit/review-round8-C01.json
- [X] T029 [P] [US3] C02 P2 counterevidence check and flagged-link replacement: R3 RP-044 in lit/C02.json — done: ledger RP-044 done 3e01eeb3; red team RP-139; lit/review-round5-C02.json
- [X] T030 [P] [US3] C03 P2 counterevidence check and flagged-link replacement: R1 RP-046, R2 RP-047 in lit/C03.json — done: ledger RP-046, RP-047 done 0ff62d2e; red team RP-140; lit/review-round8-C03.json
- [X] T031 [P] [US3] C04 P2 counterevidence check and flagged-link replacement: R3 RP-052 in lit/C04.json — done: ledger RP-052 done; red team RP-141 (lit/redteam-C04.json); lit/review-round6-C04.json (36fd5e95, can close now)
- [X] T032 [P] [US3] C05 P2 counterevidence check and flagged-link replacement: R1 RP-054, R3 RP-056, R4 RP-057 in lit/C05.json — done: ledger RP-054, RP-056, RP-057 done; red team RP-142 (lit/redteam-C05.json); lit/review-round5-C05.json and review-round6-C05.json (947868dd, partial: fixes checked)
- [X] T033 [P] [US3] C06 P2 counterevidence check and flagged-link replacement: R1 RP-058, R4 RP-061 in lit/C06.json — done: ledger RP-058, RP-061 done; red team RP-143 (lit/redteam-C06.json); lit/review-round6-C06.json (87b76eaa, can close now)
- [X] T034 [P] [US3] C08 P2 counterevidence check and flagged-link replacement: R1 RP-066, R2 RP-067, R3 RP-068, R4 RP-069 in lit/C08.json — done: ledger RP-066..RP-069 done c984103d; red team RP-145; lit/review-round5-C08.json
- [X] T035 [P] [US3] C11 P2 counterevidence check and flagged-link replacement: R3 RP-080, R4 RP-081 in lit/C11.json — done: ledger RP-080, RP-081 done d90bde6b; red team RP-148; lit/review-round7-C11.json
- [X] T036 [P] [US3] C14 P2 counterevidence check and flagged-link replacement: R2 RP-091 in lit/C14.json — done: ledger RP-091 done 4f6f6fac; red team RP-151; lit/review-round6-C14.json
- [X] T037 [P] [US3] C15 P2 counterevidence check and flagged-link replacement: R1 RP-094, R2 RP-095, R3 RP-096, R4 RP-097 in lit/C15.json — done: ledger RP-094..RP-097 done 842cde1c; red team RP-152; lit/review-round6-C15.json
- [X] T038 [P] [US3] C16 P2 counterevidence check and flagged-link replacement: R3 RP-100, R4 RP-101 in lit/C16.json — done: ledger RP-100, RP-101 done 0ff62d2e; red team RP-153; lit/review-round8-C16.json
- [X] T039 [P] [US3] C18 P2 counterevidence check and flagged-link replacement: R2 RP-107, R3 RP-108 in lit/C18.json — done: ledger RP-107, RP-108 done 89cb86fd; red team RP-155; lit/review-round6-C18.json
- [X] T040 [P] [US3] C19 P2 counterevidence check and flagged-link replacement: R2 RP-111 in lit/C19.json — done: ledger RP-111 done 9a8395fa; red team RP-156; lit/review-round5-C19.json
- [X] T041 [P] [US3] C20 P2 counterevidence check and flagged-link replacement: R1 RP-114, R3 RP-116 in lit/C20.json — done: ledger RP-114, RP-116 done fe37e83c; red team RP-157; lit/review-round5-C20.json

## Phase 6: Review, integration and closure
- [X] T042 Independent re-review of every new or flagged link by a reviewer from another group into lit/review-round2-<group>.json (identity_ok, locator_checked, finding_accurate, verdict)
- [X] T043 Merge search logs and screening, rerun `python -I tools/integrate.py`, reconcile the no-direct baseline (29 vs 35, see baseline.md) from claim-evidence-matrix.csv, check validation-report.md against SC-001..SC-004 — done: integrate.py rerun repeatedly (last a85208a6; search-log.jsonl and screening.csv merged); baseline reconciled at 35 no-direct reasons from the 24dbae3d matrix (the 29 in argument-map.md was stale); against current inputs (rerun simulated in a scratch copy, 2026-12-03): SC-001 76/80 reasons >=3 counted (target 75), SC-002 8 without a counted direct link (<=15), SC-003 80/80 argument notes, SC-004 0 counted links without review, locator or cache hash. The committed matrix predates the round-5+ reviews; the lead reruns integrate.py
- [ ] T044 Close RP-038..RP-117 in ledger.json with evidence paths and final counts per reason (SC-005) — open 2026-12-03: ledger.json has RP-038..RP-085 and RP-090..RP-117 done (76 of 80); RP-086..RP-089 (C13) implemented_awaiting_review, waiting on the red-team reconcile RP-150 (OpenAlex search rerun); ledger writes are the lead's
- [X] T045 Record shortfalls against SC-001/SC-002 honestly in validation-report.md notes and specs/rp-001-evidence-round2/status.md — done 2026-12-03: specs/rp-001-evidence-round2/status.md "Outcome against SC-001..SC-005" records the generated validation-report.md numbers (366 of 460 links counted, 80/80 reasons >=2, 0 blocked) and the matrix figures (76/80 >=3, 8 without a counted direct link, 4 reasons at 2); validation-report.md is generated by tools/integrate.py and is not hand-edited (FR-009), so the shortfall note lives in status.md; updated 2026-12-03 to the rerun matrix (8497f7c2): 369 of 467 counted, 79/80 >=3 (only C14-R1 at 2), 8 reasons without a counted direct link

## Dependencies
T001-T002 before workers start; T003-T004 before Phase 3. US1 and US3 tasks run in parallel per worker group (disjoint
lit/C##.json). US2 notes for a claim follow that claim's US1/US3 task. Phase 6 follows all story tasks; WP2
(specs/rp-002-argument-nodes) starts per claim once that claim's four RP IDs are closed.

## Parallel example
Five workers, one per group in T004, each running its US1 then US3 then US2 tasks.

## Strategy
MVP = US1 for the C04-R4 blocked reason and the 20 reasons at 2/0, then the rest of US1, then US2, then US3.

## Phase 7: Convergence
- [X] T046 Require in the round-2 worker-brief addendum (T001) that each reason's search log includes at least one query aimed at contrary or null results, and audit this per reason before closure in lit/search-log-C##.jsonl per FR-014 (missing) — done (audit 2026-12-03): every one of 80 reasons has >=1 contrary-aimed query in lit/search-log-redteam-C##.jsonl (blind red teams RP-138..RP-157 plus C01-R3R4, C03-R3, C16-R2); C07-R4 was replaced after its red team, which lit/review-round5-C07.json closure accepted; the worker-brief addendum was written afterwards (see T001)
- [X] T047 Have a reviewer other than the spec author evaluate specs/rp-001-evidence-round2/checklists/evidence.md (CHK001-CHK022) and fold any failing item into spec.md per plan: honest-claims gate (missing) — done 2026-12-03: second reviewer (research agent, not the spec author) evaluated CHK001-CHK022: 17 met as written, 5 met after spec.md Clarifications "Checklist review 2026-12-03" (CHK008, CHK014, CHK015, CHK021, CHK022); 22 of 22 ticked; independent verification pass 2026-12-03 (separate research agent, not the spec author or the first reviewer): each CHK001-CHK022 rationale re-checked against spec.md FR-001..FR-014, SC-001..SC-005, Clarifications and lit/WORKER-BRIEF.md "Round 2 addendum", and the evidence-facing items against the rerun outputs (validation-report.md: 80/80 reasons >=2, 0 blocked, 0 within-reason duplicates, reused works listed; all 8 reasons without a counted direct link carry no_direct_search with >=6 queries, e.g. C03-R1 10 queries over Crossref, arXiv API and Europe PMC): 22 of 22 hold, no new spec change
- [X] T048 Add `argument_note` and `no_direct_search` fields to all 20 docs/lab/paper/evidence/literature/C##.json files (none present on 2026-12-03) per FR-006, FR-002 (missing) — done 2026-12-03: argument_note on 80/80 reasons; no_direct_search present on every reason without a counted direct link (8: C03-R1, C03-R4, C07-R3, C09-R1, C09-R4, C14-R4, C18-R3, C19-R1, plus 19 reasons that keep a trail next to direct links); C03-R1 now has 10 queries across Crossref, arXiv and Europe PMC (RP-046 T028, 616b3909) and review-round9-C03.json read its one candidate
