# Status: RP-WP1 evidence round 2 (speckit-implement record), 2026-12-03

Implement here is restricted: the research tasks are executed by literature workers in the shared checkout
(docs/lab/paper/lit/). This file only maps tasks.md to ledger RP IDs and records status; ledger.json is authoritative.

Ledger RP-038..RP-117: in_progress 80 (synced 2026-12-03). All 80 reasons have an `argument_note`; integrate.py: 248 verified links, 80/80 reasons >=2, 70 >=3, 16 without a direct link. Open: reviewer fixes to notes/wording (running), scout candidates (lit/candidates/scout-*) to merge and re-review, T043-T048.

| Task | RP IDs | Status | Evidence |
|---|---|---|---|
| T001 worker-brief addendum | all | pending | - |
| T002 integrate.py renderer + count rule | all | done | docs/lab/paper/tools/integrate.py (06a7e40b) |
| T003 baseline snapshot | all | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T004 worker groups | all | done | groups as run: C01-C03+C17, C04-C06+C13, C07-C09+C20, C10-C12+C14, C15+C16+C18+C19 |
| T005 US1 C01 | RP-040 RP-041 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T006 US1 C02 | RP-042 RP-043 RP-045 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T007 US1 C03 | RP-048 RP-049 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T008 US1 C04 | RP-050 RP-051 RP-053 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T009 US1 C05 | RP-055 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T010 US1 C06 | RP-059 RP-060 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T011 US1 C07 | RP-062 RP-063 RP-064 RP-065 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T012 US1 C09 | RP-070 RP-071 RP-072 RP-073 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T013 US1 C10 | RP-074 RP-075 RP-076 RP-077 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T014 US1 C11 | RP-078 RP-079 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T015 US1 C12 | RP-082 RP-083 RP-084 RP-085 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T016 US1 C13 | RP-086 RP-087 RP-088 RP-089 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T017 US1 C14 | RP-090 RP-092 RP-093 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T018 US1 C16 | RP-098 RP-099 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T019 US1 C17 | RP-102 RP-103 RP-104 RP-105 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T020 US1 C18 | RP-106 RP-109 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T021 US1 C19 | RP-110 RP-112 RP-113 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T022 US1 C20 | RP-115 RP-117 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T023 US2 Argument notes | RP-038..RP-049 RP-102..RP-105 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T024 US2 Argument notes | RP-050..RP-061 RP-078..RP-081 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T025 US2 Argument notes | RP-062..RP-073 RP-114..RP-117 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T026 US2 Argument notes | RP-074..RP-077 RP-082..RP-093 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T027 US2 Argument notes | RP-094..RP-101 RP-106..RP-113 | done | lit/C##.json, lit/review-round2-*.json; claim-evidence-matrix.csv (01f37c15) |
| T028 US3 C01 | RP-038 RP-039 | pending | - |
| T029 US3 C02 | RP-044 | pending | - |
| T030 US3 C03 | RP-046 RP-047 | pending | - |
| T031 US3 C04 | RP-052 | pending | - |
| T032 US3 C05 | RP-054 RP-056 RP-057 | pending | - |
| T033 US3 C06 | RP-058 RP-061 | pending | - |
| T034 US3 C08 | RP-066 RP-067 RP-068 RP-069 | pending | - |
| T035 US3 C11 | RP-080 RP-081 | pending | - |
| T036 US3 C14 | RP-091 | pending | - |
| T037 US3 C15 | RP-094 RP-095 RP-096 RP-097 | pending | - |
| T038 US3 C16 | RP-100 RP-101 | pending | - |
| T039 US3 C18 | RP-107 RP-108 | pending | - |
| T040 US3 C19 | RP-111 | pending | - |
| T041 US3 C20 | RP-114 RP-116 | pending | - |
| T042 re-review | all | done | lit/review-round2-*.json (5 files) |
| T043 integration | all | pending | - |
| T044 ledger closure | all | pending | - |
| T045 shortfall record | all | pending | - |
