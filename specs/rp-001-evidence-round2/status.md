# Status: RP-WP1 evidence round 2 (speckit-implement record), 2026-12-03

Implement here is restricted: the research tasks are executed by literature workers in the shared checkout
(docs/lab/paper/evidence/literature/). This file only maps tasks.md to ledger RP IDs and records status; ledger.json is authoritative.

Ledger RP-038..RP-117 (re-synced 2026-12-03): done 76; RP-086..RP-089 (C13) implemented_awaiting_review, waiting on
the red-team reconcile RP-150 (OpenAlex search rerun). Earlier sync line: "Ledger RP-038..RP-117: in_progress 80 (synced 2026-12-03). All 80 reasons have an `argument_note`; integrate.py: 248 verified links, 80/80 reasons >=2, 70 >=3, 16 without a direct link. Open: reviewer fixes to notes/wording (running), scout candidates (lit/candidates/scout-*) to merge and re-review, T043-T048."

| Task | RP IDs | Status | Evidence |
|---|---|---|---|
| T001 worker-brief addendum | all | done | lit/WORKER-BRIEF.md "Round 2 addendum" (2026-12-03) |
| T002 integrate.py renderer + count rule | all | done | docs/lab/paper/tools/integrate.py (003c40b3) |
| T003 baseline snapshot | all | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T004 worker groups | all | done | groups as run: C01-C03+C17, C04-C06+C13, C07-C09+C20, C10-C12+C14, C15+C16+C18+C19 |
| T005 US1 C01 | RP-040 RP-041 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T006 US1 C02 | RP-042 RP-043 RP-045 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T007 US1 C03 | RP-048 RP-049 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T008 US1 C04 | RP-050 RP-051 RP-053 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T009 US1 C05 | RP-055 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T010 US1 C06 | RP-059 RP-060 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T011 US1 C07 | RP-062 RP-063 RP-064 RP-065 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T012 US1 C09 | RP-070 RP-071 RP-072 RP-073 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T013 US1 C10 | RP-074 RP-075 RP-076 RP-077 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T014 US1 C11 | RP-078 RP-079 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T015 US1 C12 | RP-082 RP-083 RP-084 RP-085 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T016 US1 C13 | RP-086 RP-087 RP-088 RP-089 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T017 US1 C14 | RP-090 RP-092 RP-093 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T018 US1 C16 | RP-098 RP-099 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T019 US1 C17 | RP-102 RP-103 RP-104 RP-105 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T020 US1 C18 | RP-106 RP-109 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T021 US1 C19 | RP-110 RP-112 RP-113 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T022 US1 C20 | RP-115 RP-117 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T023 US2 Argument notes | RP-038..RP-049 RP-102..RP-105 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T024 US2 Argument notes | RP-050..RP-061 RP-078..RP-081 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T025 US2 Argument notes | RP-062..RP-073 RP-114..RP-117 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T026 US2 Argument notes | RP-074..RP-077 RP-082..RP-093 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T027 US2 Argument notes | RP-094..RP-101 RP-106..RP-113 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (796fd962) |
| T028 US3 C01 | RP-038 RP-039 | done | ledger RP-038, RP-039 done; lit/review-round8-C01.json |
| T029 US3 C02 | RP-044 | done | ledger RP-044 done; lit/review-round5-C02.json |
| T030 US3 C03 | RP-046 RP-047 | done | ledger RP-046, RP-047 done; lit/review-round8-C03.json |
| T031 US3 C04 | RP-052 | done | ledger RP-052 done; red team RP-141; lit/review-round6-C04.json |
| T032 US3 C05 | RP-054 RP-056 RP-057 | done | ledger RP-054, RP-056, RP-057 done; red team RP-142; lit/review-round5-C05.json, review-round6-C05.json |
| T033 US3 C06 | RP-058 RP-061 | done | ledger RP-058, RP-061 done; red team RP-143; lit/review-round6-C06.json |
| T034 US3 C08 | RP-066 RP-067 RP-068 RP-069 | done | ledger RP-066..RP-069 done; lit/review-round5-C08.json |
| T035 US3 C11 | RP-080 RP-081 | done | ledger RP-080, RP-081 done; lit/review-round7-C11.json |
| T036 US3 C14 | RP-091 | done | ledger RP-091 done; lit/review-round6-C14.json |
| T037 US3 C15 | RP-094 RP-095 RP-096 RP-097 | done | ledger RP-094..RP-097 done; lit/review-round6-C15.json |
| T038 US3 C16 | RP-100 RP-101 | done | ledger RP-100, RP-101 done; lit/review-round8-C16.json |
| T039 US3 C18 | RP-107 RP-108 | done | ledger RP-107, RP-108 done; lit/review-round6-C18.json |
| T040 US3 C19 | RP-111 | done | ledger RP-111 done; lit/review-round5-C19.json |
| T041 US3 C20 | RP-114 RP-116 | done | ledger RP-114, RP-116 done; lit/review-round5-C20.json |
| T042 re-review | all | done | lit/review-round2-*.json (5 files) |
| T043 integration | all | done | integrate.py outputs regenerated (3dc20cd6); see tasks.md note |
| T044 ledger closure | all | open | 76 of 80 done; RP-086..RP-089 (C13) implemented_awaiting_review until RP-150 is reconciled |
| T045 shortfall record | all | done | "Outcome against SC-001..SC-005" below |
| T046 contrary-query audit | all | done | lit/search-log-redteam-C##.jsonl (80 of 80 reasons) |
| T047 checklist second review | - | done | checklists/evidence.md 22 of 22 ticked; spec.md Clarifications "Checklist review 2026-12-03"; independent verification pass 2026-12-03 (tasks.md T047 note) |
| T048 argument_note and no_direct_search | all | done | 80/80 notes; trail on all 8 reasons without a counted direct link (C03-R1: 10 queries, 3 sources) |

## Outcome against SC-001..SC-005 (T045), 2026-12-03

Numbers from the generated `docs/lab/paper/validation-report.md` and `claim-evidence-matrix.csv` (tools/integrate.py
output rerun 2026-12-03, committed at 8497f7c2; neither file is hand-edited, FR-009):
- Links: 467 proposed, 369 verified and counted (target 240), 295 unique works, 160 of the counted links indirect.
- SC-001: 79 of 80 reasons have 3 or more counted links (target 75): met. Shortfall: C14-R1 stays at 2 counted links
  (C09-R1, C17-R2 and C19-R2 reached 3 in 8497f7c2).
- 80 of 80 reasons have at least 2 counted links; 0 blocked (C04-R4, blocked in round 1, now has 3 counted links).
- SC-002: 8 reasons have no counted direct link (C03-R1, C03-R4, C07-R3, C09-R1, C09-R4, C14-R4, C18-R3, C19-R1; target
  at most 15): met; each has a no_direct_search trail in lit/C##.json.
- SC-003: 80 of 80 reasons carry an argument_note: met.
- SC-004: 0 counted links lack a review, locator or cache hash under the integrate.py counting rule; the report lists 2
  proposed links without any review, which are therefore not counted.
- SC-005: 76 of 80 ledger tasks done; RP-086..RP-089 (C13) open until the RP-150 red-team reconcile reruns its
  OpenAlex searches (T044 open).
