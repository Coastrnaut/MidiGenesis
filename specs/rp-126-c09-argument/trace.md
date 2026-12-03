# RP-126 node self-audit after red team RP-146 (2026-12-03)

Node: `docs/lab/paper/argument-nodes/C09.md`, 266 words (`wc -w`, header included; hard limit 275, target 250).
Six fields present (claim, warrant, qualifiers, strongest counterargument with response, experiments, edges) plus the
check line.

| Statement | Source in `lit/C09.json` (or record) | Status |
|---|---|---|
| WAL designed to recover committed state | C09-R1 links Haerder-Reuter, Gray (principle papers) | counted |
| Earlier states addressable; MOODS persisted, SHARP/IteraSong in-session | C09-R2 links + `directness_scope` | counted |
| Branches isolate alternatives | C09-R3 links Decibel, OrpheusDB, MOODS, SHARP | counted |
| Open-format archives transfer; CDE author-run | C09-R4 links RO-Crate, CDE | counted |
| Ryan (formats readable 20+ years) | C09-R4 link, `merged_from: redteam-RP-146` | pending re-review, marked |
| R1-R4 exclusions | `revised_text` of each reason, RP-146 wording_log | narrowed |
| 11 applications (Pillai) | C09-R1 contrary, reviewed | counted contrary |
| 13 of 15 SSDs; under 10% commits; 74% scripts; 20-42% agent conflicts | RP-146 merges (Zheng 2013, Maes-Bermejo 2022, Trisovic 2022, Xu 2026) | pending re-review, marked |
| Engineering tests (process kill, write failure, edit race, promotion, archive round trip) | `.autonomy/ledger.json` MG-339/350/351/353/388/390/565/567 state pass; test logs in `.autonomy/evidence/MG-386/...`, `MG-551/...`, `MG-577/...` | engineering record, not paper evidence |
| X4 80/80, X1 72/72 and 60/60 | `adversarial-review.md` / X results (unchanged from earlier node) | experiment record |

Untraced factual statements: 0. Guarantee claims: 0 ("designed (not measured)"; "C09 measures nothing").
