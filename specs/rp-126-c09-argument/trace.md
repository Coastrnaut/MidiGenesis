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

# RP-126 round-5 self-audit (2026-12-03, review-round5-C09.json)

Node `docs/lab/paper/argument-nodes/C09.md`: 274 words (`wc -w`, whole file incl. header and Check line, the rule of
earlier rounds; limit 275). Changes word-neutral: Qualifiers "reading" -> "interpreting" the tables; Check line round-5.
Optional "20% (same-agent)" counterargument wording not applied: dropping the 42% cross-agent figure would weaken the
stated counterargument, and the range is accurate.

Counts by simulating tools/integrate.py (load_reviews, countable, prov_ok) over lit/C09.json with all review files:
R1 2/0, R2 5/3, R3 4/2, R4 3/0 (unchanged from round 4 and the matrix). Every link keeps access full_text; links
without source_url are pre-round-2 (revision < 3) and need none under prov_ok; no link field was dropped.

Sterman et al. CSCW 2022 read in full (CC-BY author copy, sha256 a4a69194...) and merged as R3 contrary (awaiting
re-review); it changes no answer: it concerns promoting one main line and adoption, not branch isolation.
Claim-level redteam_response CL-01 b, CL-02 c, CL-03 b added; answer_type on all 49 per-reason items.

# RP-126 FR-002 joining clause (2026-12-03, RP-002)

| Statement | Source in `lit/C09.json` (or record) | Status |
|---|---|---|
| Jointly, each reason gives one designed property, under its named conditions; R2 also limits history to changes, not causes | revised_claim (designed recovery, restoration, isolation, transfer); C09-R1..R4 revised_text; C09-R2 argument_note ('history is not causal provenance'); node Qualifiers (conditions) | counted (joins R1-R4; no new fact) |
| Edges: shares premises with C07 (Gray, Haerder-Reuter; count once; Pillai contrary in both) | C09-R1 argument_note (Pillai contrary); review-round4-C09 (Pillai counted once as contrary); review-round5-C09 node_review.edges; argument-nodes/C07.md counterargument (Pillai conceded) | corrected |

Node words: 274 (node_words.py, RP-002 rule); 252 before.

Note (2026-12-03, convergence T034): the word counts above used whole-file `wc -w`, the rule of earlier rounds. The
rule is now RP-002 (six field lines, bold labels included; heading, bullet markers and Check excluded): the node counts
274 (297 by whole-file `wc -w`); hard limit 275.
