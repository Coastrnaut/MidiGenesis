# Tasks: Evidence C10-R4 (RP-077)

**Input**: specs/rp-077-c10-r4-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c10-r4-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c10/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C10.json), and after RP-075 has
handled arXiv 2610.41045 under C10-R2 (identical fields). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Confirm the pre-merge snapshot of C10-R4 exists in sk-c10/before.json (counts: counted 3, direct 1, contrary 1), or write it from lit/C10.json
- [X] T002 [P] List the 3 candidates in lit/candidates/scout-sys/C10-R4.json with work_key, cache_file, cache_sha256, locator, verdict_proposed, directness and the clause each would support (content | store exposed | default retention) in sk-c10/r4-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C10.json just before editing; confirm "proceed" and that only C10-R4 will be touched by this feature in lit/C10.json
- [X] T004 Check for duplicates against every C10-R4 link, contrary entry and removed link (Carlini et al. was removed in revision 2) in sk-c10/r4-candidates.txt

## Phase 3: User Story 1 - the retained-store half gets measured support (P1)

Goal: C10-R4 gains verified links for "a retained store is exposed" and "retention is default elsewhere".

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [X] T005 [P] [US1] Verify identity of the agent-memory study (ACL Anthology / Crossref 10.18653/v1/2025.acl-long.1227; OpenAlex W4412889952; arXiv 2502.13172) and the CHI 2026 walkthrough (Crossref 10.1145/3772318.3791054; OpenAlex W7128728122; arXiv 2602.10684), bearer header from the key file, never printed; log each lookup tagged RP-077 in lit/search-log-C10.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2502.13172.pdf (2889bf34...), docs/pdf/arxiv-2602.10684.pdf (4cd10579...) and docs/pdf/arxiv-2610.41045.pdf (fb9112ba...) and record the comparison in sk-c10/r4-verify.json
- [X] T007 [US1] Read the agent-memory study Abstract and Sec 1 (p. 1), Sec 4.2 and Table 1 (p. 4), Table 2 (p. 5) in docs/pdf/arxiv-2502.13172.pdf; confirm 30 prompts, 50 (healthcare) and 26 (web shopping) private queries from 200-record memories, growth with memory size; record the transfer limit (memory used as demonstrations; attacker query access); clause "store exposed", in sk-c10/r4-verify.json
- [X] T008 [US1] Read the CHI walkthrough Sec 3 method (pp. 3-4), Sec 4.1 and Fig. 4 (pp. 7-9) in docs/pdf/arxiv-2602.10684.pdf; confirm six platforms, default retention and reuse (Gemini 18-month default auto-delete), persistence after account deletion, ambiguous controls; clause "default retention", in sk-c10/r4-verify.json
- [X] T009 [US1] Read arXiv 2610.41045 Abstract and Sec 1 (p. 1); confirm 239 of 240 conversations exposed a sensitive attribute and 45.0% several; reuse its RP-075 identity verification (identical fields); clause "content"; directness by the C10 rule (default indirect), in sk-c10/r4-verify.json
- [X] T010 [US1] Merge each passing candidate into reasons[C10-R4].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-sys", "music_domain": false, a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}, and an entailment that begins with its clause tag; a candidate whose verified finding limits the reason goes to contrary with a bearing (FR-005), in lit/C10.json
- [X] T011 [US1] Add one screening row per candidate (stage full_text, decision, reason with verification result and RP-077, claim_reason C10-R4) to lit/screening-C10.csv

## Phase 4: User Story 2 - the limits of retention controls stay conceded (P1)

Goal: The note cites each link only for its clause and keeps the concessions.

Independent test: quickstart.md step 3; contract item 4.

- [X] T012 [US2] Rewrite reasons[C10-R4].argument_note in 4 sentences or fewer (research R4): (1) content by three counted methods (Mireshghallah with the Presidio caveat, Zhang, Tran self-report); (2) a retained store is extractable (agent memory) and platforms keep histories by default (CHI walkthrough); (3) entailment: opt-in retention avoids creating the store by default; (4) concede no evaluated opt-in local store, the agent-memory transfer limit, and that retention does not limit what users send (Zhang Sec 5.3.1); keep revised_text unchanged (FR-014); set argument_note_revision to 4, in lit/C10.json
- [X] T013 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature, each for its clause; fix if not, in lit/C10.json

## Phase 5: Polish

- [X] T014 Check that every lookup from T005-T009 appears in lit/search-log-C10.jsonl (notes "RP-077") and every candidate in lit/screening-C10.csv
- [X] T015 Validate the JSON (parse), the CSV (constant column count), the unchanged other reasons and arXiv 2610.41045's identical fields in C10-R2 and C10-R4, for lit/C10.json and lit/screening-C10.csv
- [X] T016 Run quickstart.md steps 1-6 and append the counts (counted / merged links / moved to contrary / dropped, and whether SC-002 was met) under a "Results" heading in specs/rp-077-c10-r4-evidence/quickstart.md

## Dependencies

- RP-075 (arXiv 2610.41045 under C10-R2) → Phase 2; Phase 1 → Phase 2 (needs "proceed") → US1 → US2 → Polish.
- Within US1: T005 and T006 in parallel; T007-T009 need T006; T010 needs T005-T009.

## Parallel example

- T005 and T006 run together; T002 runs alongside T001.

## Implementation strategy

MVP: US1 (verified merges with clause tags). Then US2 (note). If no candidate supports the store-exposed clause after
verification, SC-002 is reported as unmet, not padded. Stop at "implemented, awaiting re-review".

## Phase 6: Convergence

- [X] T017 Add the store-exposure clause to C10-R4 revised_text per lit/review-round3-C10.json claim_wording.r4_revised_text and log the change in wording_log (lead-approved exception to FR-014), in lit/C10.json per FR-014 (contradicts)
- [X] T018 Mark Wang et al. (arXiv 2610.41045) in C10-R4 partial, illustrative, not counted (topic-selected synthetic sample cannot show prevalence), and the CHI 2026 walkthrough partial, context only (status quo, no measured exposure); keep their identity fields; set review_status, in lit/C10.json per FR-013 (contradicts)
- [X] T019 Update the ACL 2025 agent-memory entry: extraction "generally grew" with memory size (Table 2 not monotonic) and the stored queries are benchmark task queries, not real users' data; set review_status, in lit/C10.json per FR-003 (partial)
- [X] T020 Relabel Mireshghallah et al. (arxiv:2407.11438) and Zhang et al. (doi:10.1145/3613904.3642385) direct in C10-R4 under the C10 rule with lead_fix "directness per C10 rule (lead, round 3)", in lit/C10.json per FR-008 (partial)
- [X] T021 Rewrite the C10-R4 argument_note: prevalence from Mireshghallah, Zhang and Tran only; store exposure from the ACL study ("generally grew"); CHI walkthrough as context outside the "it follows" sentence; Wang not cited for prevalence; keep the concessions and 4 sentences, in lit/C10.json per FR-009 (contradicts)
- [X] T022 Log the round-3 fix pass (tag RP-077) in lit/search-log-C10.jsonl and update the quickstart Results, in specs/rp-077-c10-r4-evidence/quickstart.md per FR-012 (partial)

## Phase 7: Convergence

- [X] T023 Verify and merge Grassl et al., JDSR 2021 (doi:10.33621/jdsr.v3i1.54) as a C10-R4 contrary entry (93.8% agree decisions; defaults steer choices), merged_from "redteam-RP-147", revision 3, awaiting re-review, in lit/C10.json per redteam-C10.json R4 audit.missed_contrary (missing)
- [X] T024 Verify and merge Grosse and Ebert 2025 (arxiv:2510.27275) as a C10-R4 contrary entry (about half report not sharing sensitive data or editing inputs; 76.5% unsure about training opt-out), same merge fields; record Brandimarte et al. 2013 as a lead not merged (no open-access copy verified), in lit/C10.json per redteam-C10.json R4 audit.missed_contrary (missing)
- [X] T025 Narrow C10-R4 revised_text to general-purpose chatbot transcripts (with Mireshghallah's public or fictional names caveat), default-off retention that does not limit provider-side retention, and unmeasured MidiGenesis composition transcripts; wording_log entry citing RP-147, in lit/C10.json per redteam-C10.json R4 verdict narrow and audit.cherry_picking (contradicts)
- [X] T026 Answer the click-through point: the transcript opt-in is an off-by-default settings checkbox, not a consent prompt (src/gui/transcript_controls.cpp), and self-reports vary (Grosse and Ebert vs Tran); rewrite the C10-R4 argument_note in 4 sentences, in lit/C10.json per redteam-C10.json R4 must_answer (missing)
- [X] T027 Record a redteam_response on C10-R4 answering every R4 audit item, the verdict and must_answer, add screening rows and a search-log line tagged RP-077, and update the quickstart Results, in lit/C10.json, lit/screening-C10.csv, lit/search-log-C10.jsonl and specs/rp-077-c10-r4-evidence/quickstart.md per redteam-C10.json R4 (missing)

## Phase 8: Convergence

- [X] T028 Verify Brandimarte, Acquisti and Loewenstein 2013 (doi:10.1177/1948550612455931): Crossref identity, author-hosted copy from cmu.edu cached in docs/pdf with sha256, Study 3 results read (pp. 344-345, Fig. 3); merge as an indirect C10-R4 contrary entry (more perceived control over release raised disclosure; with a default-off publication box every participant in the explicit-control conditions opted in), merged_from "redteam-RP-147", revision 3, awaiting re-review; rework RT4-06 (answer_type c); add a screening row, in lit/C10.json and lit/screening-C10.csv per review-round4-C10.json unmerged_lead_review and missed_contrary (missing)
- [X] T029 Replace "defaults strongly steer such choices (Grassl et al.)" in C10-R4 revised_text with "defaults steered such choices (Grassl et al.: odds of choosing the preselected option about doubled in one experiment, no default effect in the other)"; wording_log entry; rework RT4-01 (answer_type b), in lit/C10.json per review-round4-C10.json claim_wording.r4_revised_text and RT4-01 (contradicts)
- [X] T030 Update the Grassl et al. entry: add Sec 3.2.1 p. 20 to the locator, Experiment 2 odds ratio 0.47 (about doubled odds) and obstruction about 2.5, no measurable dark-default effect in Experiment 1, about 40% did not read the text; round-4 review_status; set Grosse and Ebert round-4 review_status, in lit/C10.json per review-round4-C10.json contrary_reviews C10-R4 (partial)
- [X] T031 Settle Mireshghallah et al. (arxiv:2407.11438) and Zhang et al. (doi:10.1145/3613904.3642385) directness in C10-R4 as indirect, matching their counting reviewers (review-C10-C12-C13-C14.json; review-rereview), with the C10-rule reason (content analyses of general chatbot logs that test no retention mechanism; Tran et al. and Grosse and Ebert stay direct as reviewed surveys of LLM-application users); record in lead_fix and note, in lit/C10.json per FR-008 and review-round4-C10.json reasons C10-R4 (contradicts)
- [X] T032 Rewrite the C10-R4 argument_note (rev 7): add the control-paradox counterpoint (Brandimarte et al.: perceived control can raise what people disclose, so a visible transcript control does not bound what is sent to the provider); Grassl at its measured strength; drop "(pending re-review)" for Grassl and Grosse and Ebert; keep 4 sentences, in lit/C10.json per review-round4-C10.json argument_notes C10-R4 (contradicts)
- [X] T033 Append the round-4 note to C10-R4.note, log the pass (tag RP-077, round 4; OpenAlex W2143953012 for Brandimarte, later batch call 429) in lit/search-log-C10.jsonl and update the quickstart Results (4 countable, 2 direct), in specs/rp-077-c10-r4-evidence/quickstart.md per FR-012 (partial)

## Phase 9: Convergence

- [X] T034 Clear Brandimarte et al. (doi:10.1177/1948550612455931): review_status 'reviewed: contrary, accurate, indirect (independent-review-round5-C10 ...)'; drop 'pending re-review' from the C10-R4 argument_note; wording_log entry, in lit/C10.json per review-round5-C10.json contrary_reviews and argument_notes C10-R4 (contradicts)
- [X] T035 Recode RT4-02 answer_type a -> b; replace 'awaiting re-review' in RT4-04, RT4-05 (round 4) and RT4-06 (round 5) answers, in lit/C10.json per review-round5-C10.json redteam_response_review (contradicts)
- [X] T036 Fix the Grassl et al. locator to 'Abstract (p. 1); Sec 2.2.1 Main Analyses (pp. 12-14); Sec 3.2.1 Main Analyses, Experiment 2 (pp. 19-20)'; round-5 review_status; record a round-5 review_response on C10-R4; append the round-5 note, log the pass (tag RP-077, round 5) and update the quickstart Results (4/2 unchanged), in lit/C10.json, lit/search-log-C10.jsonl and specs/rp-077-c10-r4-evidence/quickstart.md per review-round5-C10.json (partial)
