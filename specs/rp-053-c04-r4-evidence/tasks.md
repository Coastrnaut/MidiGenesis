# Tasks: Evidence C04-R4 (RP-053)

**Input**: specs/rp-053-c04-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed"; run after RP-052's writes (same file).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c04/r4/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c04/r4/ (never inside the repo)

## Phase 2: Foundational
- [X] T002 Re-read lit/C04.json and snapshot C04-R4 (text, revised_text, status, links NP-Bench/Cassandra/Brun/TeamWATCH, contrary Zhang/Cassandra/NP-Bench Sec 6.1, removed_links, argument_note) to sk-c04/r4/pre.json

## Phase 3: User Story 1 - Replaced reason rests on verified evidence (P1)
Goal: reviewer fixes applied to the lists; 4 candidates verified and merged by bearing or dropped; music trail recorded.
Independent test: quickstart.md steps 1-3.
- [X] T003 [US1] Move Cassandra (doi:10.1109/icse.2013.6606619) and TeamWATCH (doi:10.1371/journal.pone.0193562) from C04-R4.links to C04-R4.removed_links in lit/C04.json, each as {work_key, title, removed_in: 3, reason} quoting the round-2 verdict "partial" and its note from lit/review-round2-C04-C05-C06-C13.json; keep Cassandra's single contrary entry; do not add TeamWATCH to contrary
- [X] T004 [US1] Re-read NP-Bench Sec 6.1 and Sec 8 in its cached PDF (find by the link's cache_sha256 in docs/pdf/) and confirm the existing contrary entry (sequential-dependency tie) has an accurate locator and finding; fix it if not
- [X] T005 [P] [US1] Identity via Crossref (User-Agent `MidiGenesis-research/0.1`) for doi:10.1145/3842650.3843171 (STALE "Passes Alone, Fails Together", EXPRESS 2026; if it does not resolve, use arXiv 2609.25396 via OpenAlex and set version "preprint"), doi:10.1109/icra57147.2024.10610855 (RoCo), doi:10.1109/icra57147.2024.10610676 (HMAS); OpenAlex (bearer header, key never printed) for arXiv 2510.18893 (CodeCRDT); compare with lit/candidates/scout-llm/C04-R4.json; log each call in lit/search-log-C04.jsonl tagged "RP-053"
- [X] T006 [P] [US1] Recompute sha256: docs/pdf/arxiv-2609.25396.pdf = e0d15f430eabad091ef4f6c591c189f3095990c505b7a958d917ba3d65e3b1e3; docs/pdf/arxiv-2307.04738.pdf = 0f453bf7ed13b216ab0d8a5b8e4d2fee6083fbb5b882c63ad717f5051ff263eb; docs/pdf/arxiv-2309.15943.pdf = 16ceccc4e4f088d1764938253999b9481fd1dfb07478ed4b13b1e1b1aaa93adb; docs/pdf/arxiv-2510.18893.pdf = 5c5771fc07f6375685ade976f9c7c59761cd3feae08be8ff00f74e5e3b7c14e8
- [X] T007 [US1] Extract text with pdftotext to sk-c04/r4/ and read locators: STALE Abstract, Sec 2, Sec 4 Table 2 (105/108; 89/108; 1 of 834 mined pairs); RoCo Sec 3.2, Sec 5.1 Table 2; HMAS Sec IV-C Table I, Fig. 7; CodeCRDT Abstract, Sec 4-5 Tables 3-5 (sample size of the semantic-conflict inspection). Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T008 [US1] Duplicate check against all C04-R4 links and contrary items in lit/C04.json
- [X] T009 [US1] Merge verified STALE, RoCo and HMAS into C04-R4.links: keep every field, "revision": 3, "merged_from": "scout-llm", "verified" {identity, hash_match, locator_read, date}; STALE directness as NP-Bench ("direct" for this reason, mismatch reported), entailment = contrast half plus declared-change visibility via an oracle message (in limitations); RoCo and HMAS "indirect", robots not tracks
- [X] T010 [US1] Merge verified CodeCRDT into C04-R4.contrary with a `bearing` (shared claimable state prevents textual but not semantic conflicts; estimate from a manual sample) and "merged_from": "scout-llm"; if the sample is too weak to bear either way, drop with a logged reason
- [X] T011 [US1] Run at least 4 new music queries (research.md D5: 2 OpenAlex, 2 Crossref) for scheduling or conflict detection among music-generating agents or collaborative music editing; log each; screen hits
- [X] T012 [US1] If a music study is found, verify and merge it as in T005-T009; otherwise add C04-R4.no_direct_search {date, queries[>=6 over >=2 sources, including the 2 already logged], conclusion}
- [X] T013 [US1] If verification drops NP-Bench, reword or retire C04-R4 (keep `text`), else leave `revised_text` unchanged

## Phase 4: User Story 2 - Argument note applies the reviewer fixes (P1)
Independent test: quickstart.md step 4.
- [X] T014 [US2] Rewrite C04-R4.argument_note in lit/C04.json (<= 4 sentences, research.md D6): scheduling itself rests on one single-author preprint (NP-Bench: scripted tier by construction; live arm bundles timing with exact contract information); Brun and STALE show unscheduled conflicts stay unseen; robotics plan checks are analogues; concede the sequential-dependency tie and CodeCRDT's unseen semantic conflicts; scheduling is a precondition for clean parallel integration, not evidence of a multi-agent benefit; do not say Cassandra exposed conflicts or that TeamWATCH tests scheduling

## Phase 5: Logging
- [X] T015 [US1] Append screening rows to lit/screening-C04.csv: one per candidate (4), one each for the Cassandra and TeamWATCH removals, and one per screened trail hit (claim_reason=C04-R4)
- [X] T016 [US1] Confirm every T005 and T011 registry call has a line in lit/search-log-C04.jsonl

## Phase 6: Polish
- [X] T017 Run quickstart.md steps 1-6 and fix failures in the three lit files only
- [X] T018 Validate lit/C04.json parses; C04-R4 has >= 2 counted or newly merged supporting links; status: "implemented, awaiting re-review"; report the STALE/NP-Bench directness labelling to the lead

## Dependencies
T001 → T002 → T003 → T004 → T005, T006 (parallel) → T007 → T008 → T009/T010 → T011 → T012 → T013 → T014 → T015 → T016 → T017 → T018.
T011 may run in parallel with T005-T008 (log appends only).

## Implementation strategy
MVP = reviewer fixes plus verified merges (US1); then the note (US2).

## Phase 7: Convergence

- [X] T019 Correct STALE (doi:10.1145/3842650.3843171) in C04-R4.links: in the Django tier one patch is scripted and one GPT-5.5 agent writes the other, so the 97% joint-failure rate is by task design; mined pairs failed in 1 of 834 mini-swe-agent runs; the "informed" arm is effectively serial order; mark round-3 verdict partial, countable for the visibility/contrast half only, per FR-003 and review-round3 STALE (contradicts)
- [X] T020 Move RoCo (doi:10.1109/icra57147.2024.10610855) from C04-R4.links to C04-R4.removed_links keeping the entry, with the round-3 verdict (validation kept in the ablation, only reasons withheld; Sweep Floor tied, two tasks within 1 SE; ablation arm has 2x episode budget; oracle central planner beat Dialog on 4/6) and "moved to C04-R3 (RP-052 T017)", per review-round3 RoCo (partial)
- [X] T021 Add to HMAS (doi:10.1109/icra57147.2024.10610676) C04-R4 limitations that conflict catching rests on one example dialogue (Fig. 7) and that extra calls are bundled with checking; mark round-3 verdict partial, per review-round3 HMAS R4 (partial)
- [X] T022 Rewrite C04-R4.argument_note (<= 4 sentences) with the corrected STALE (constructed tasks; mined pairs 1/834), RoCo removed, HMAS as a one-dialogue analogue, the CodeCRDT inconsistency, Cassandra/TeamWATCH removal kept; no music study, per FR-006 and review-round3 argument_notes C04-R4 (partial)
- [X] T023 Add to CodeCRDT (arxiv:2510.18893) contrary limitations/bearing that its semantic-conflict rates are internally inconsistent (5-10% overall vs 20% simple and 80% complex), per review-round3 CodeCRDT (partial)
- [X] T024 Add a round-3 note to the TeamWATCH removed_links entry: treated as STALE is (visibility/contrast half only), removal stands, per review-round3 TeamWATCH (partial)
- [X] T025 Update C04-R4.counting: counted_now NP-Bench and Brun; STALE and HMAS partial (contrast half / analogue), RoCo moved to R3, review count 2, per FR-001 (partial)
- [X] T026 Add "in constructed tasks" to the contrast half of C04-R4.revised_text and log the change in wording_log, per review-round3 r4 wording (partial)

## Phase 8: Convergence

- [X] T027 Verify CooperBench (arxiv:2601.13295, Sec 5, Fig. 5: a first-turn plan message co-occurs with merge conflicts 29.4% vs 51.5%, observational; communication did not raise success; spatial vs semantic coordination) and merge it into C04-R4.links (spatial half) as revision 3, merged_from "redteam-RP-141", with its limits as counterevidence; answer RT4-03 (c) per redteam audit R4 missed_contrary (missing)
- [X] T028 Reword C04-R4.revised_text (lead rule 4): declared scopes and a schedule expose and reduce spatial (same-file, same-line) conflicts only, not semantic ones, and avoiding conflicts did not raise task success; NP-Bench is 9 scripted scenarios by one author; log in wording_log; answer RT4-01 (b), RT4-02 (b), RT4-07 (b) per redteam proposed_wording and must_answer C04-R4 (missing)
- [X] T029 Verify Owhadi-Kareshk et al. (doi:10.1109/esem.2019.8870173, read copy arXiv 1907.06274; precision 0.48-0.63) and merge into C04-R4.contrary; answer RT4-05 (c) per redteam audit R4 (missing)
- [X] T030 Check Wu 2026 "Informed but Still Colliding" (doi:10.5281/zenodo.23113537): the record (resolves to 23467694) is a replication package (dataset) with no manuscript file; record it as unverified in lit/screening-C04.csv only and log the record lookup in lit/search-log-C04.jsonl; answer RT4-04 (c) per lead rule 5 (missing)
- [X] T031 Add a directness_note to STALE (direct for communicating a finished change between parallel agents, not for explicit scheduling) and keep it contrast-half only; answer RT4-06 (b) and RT4-08 (b) per redteam audit R4 cherry_picking/directness_disputes (missing)
- [X] T032 Rewrite C04-R4.argument_note (<= 4 sentences) and update `counting` for the spatial-only scope, CooperBench, the success concession and NP-Bench's n; answer RT4-09 (c) per redteam base_rate_comment R4 (missing)
- [X] T033 Add C04-R4.redteam_response with one entry per finding RT4-01..RT4-09, per redteam-C04.json reasons C04-R4 (missing)
- [X] T034 Append screening rows (claim_reason C04-R4) for CooperBench and Owhadi-Kareshk (include, verified) and Wu 2026 (unverified) to lit/screening-C04.csv (missing)

## Phase 9: Convergence

- [X] T035 Add CooperBench's controlled with/without-communication result (Fig. 5b: communication significantly reduced merge conflicts for Claude Sonnet 4.5, GPT-5, MiniMax M2 and Qwen; Fig. 5a: success not significantly changed) to the C04-R4 CooperBench link and to revised_text, so the support is not only observational, per review-round4 links C04-R4 and lead (partial)
- [X] T036 Narrow the Owhadi-Kareshk bearing to "history-based conflict predictors are imprecise for conflicting merges" (Random Forest over Git features; precision 0.48-0.63, recall 0.68-0.83; seven languages, 744 repositories; safe merges predicted at precision 0.97-0.98), correcting the earlier "several programming languages", per review-round4 contrary_reviews Owhadi-Kareshk (partial)
- [X] T037 Complete redteam_response RT4-05 with a round-4 completion, per review-round4 redteam_response_review (partial)
- [X] T038 Rewrite C04-R4.argument_note (<= 4 sentences): name the history-based predictor mechanism instead of "early warnings", add CooperBench Fig. 5b, per review-round4 argument_notes C04-R4 (partial)
- [X] T039 Record in counting that Wu 2026 stays unverified and must be re-checked before closure (only randomized test of R4 on the same benchmark), per review-round4 wu2026_review (partial)
- [X] T040 Append one search-log line for the round-4 local verification, per logging rules (missing)

## Phase 10: Convergence

- [X] T041 Add source_url https://arxiv.org/pdf/2601.13295 to the CooperBench C04-R4 link only after confirming the served file's sha256 equals cache_sha256, and set counted_for to 'spatial half only (channel contrast controlled, scope declarations observational)'; update C04-R4.counting, per review-round5-C04 issue 2 (missing)
- [X] T042 Reword C04-R4.revised_text and argument_note: communication, which agents used to declare files and line ranges, significantly reduced merge conflicts against a no-communication control for four of five models; the channel is the controlled contrast, the scope declarations observational, after re-reading Sec 5 and Fig. 5, per review-round5-C04 issue 9 (partial)
- [X] T043 Record C04-R4.round5_review_response with answer types, wording_log entries and a search-log line, and confirm R4 counts 3/2, per FR-008 and review-round5-C04 reasons C04-R4 (missing)

## Phase 11: Convergence

- [X] T044 Pin the CooperBench (arxiv:2601.13295) C04-R4 source_url to https://arxiv.org/pdf/2601.13295v2 only after fetching it and confirming its sha256 equals cache_sha256 (review's explicit instruction), record C04-R4.round6_review_response, append a search-log line, and confirm R4 counts 3/2, per review-round6-C04 issue R6-4 and FR-007 (missing)
