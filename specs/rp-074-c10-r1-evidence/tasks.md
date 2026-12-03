# Tasks: Evidence C10-R1 (RP-074)

**Input**: specs/rp-074-c10-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c10-r1-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c10/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C10.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Read the current C10-R1 entry (links, contrary, argument_note, argument_note_revision) and write a pre-merge snapshot of all four reasons (counts: C10-R1 counted 4, direct 1, contrary 2) to sk-c10/before.json from lit/C10.json
- [X] T002 [P] List the 5 candidates (4 from lit/candidates/scout-sys/C10-R1.json, 1 from lit/candidates/scout-contra/C10.json) with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c10/r1-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C10.json just before editing; confirm the lead has said "proceed" and that only C10-R1 will be touched by this feature (spec: concurrent-edit edge case) in lit/C10.json
- [X] T004 Check for duplicates: compare each candidate's DOI, arXiv ID and title with every C10-R1 link and contrary entry; record that POMACS and Ollama in the Wild are distinct studies of the same phenomenon (FR-014) in sk-c10/r1-candidates.txt

## Phase 3: User Story 1 - verified LLM-application evidence (P1)

Goal: C10-R1 gains verified direct LLM-application links beside the normative ones.

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [X] T005 [P] [US1] Verify identity of LLM-Redactor (arXiv record 2604.12064; OpenAlex W7154474825, bearer header from the key file, never printed) and PoPETs (Crossref 10.56553/popets-2026-0015; OpenAlex W7125652705); log each lookup tagged RP-074 in lit/search-log-C10.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2604.12064.pdf (36bff4c9...) and docs/pdf/popets-2026-0015.pdf (b496acc6...) and record the comparison in sk-c10/r1-verify.json
- [X] T007 [US1] Read LLM-Redactor Sec 4.1 (p. 5), Sec 7.2 and Table 6 (pp. 7-8), Sec 7.9 (p. 12) in docs/pdf/arxiv-2604.12064.pdf; confirm 15.3% (redaction only, PII prompts), 43.6% (combined, implicit identity) and the local-coverage range; mark the local-route zero leakage as by construction (FR-013) in sk-c10/r1-verify.json
- [X] T008 [US1] Read PoPETs Abstract and Sec 1 (p. 1) in docs/pdf/popets-2026-0015.pdf; confirm 5,286 GPTs, 44,102 parameters, about 35% enabling sensitive or identifying data sharing, 15% full policy disclosure; note "declared, not observed" in limitations, in sk-c10/r1-verify.json
- [X] T009 [US1] Merge each passing supporting candidate into reasons[C10-R1].links keeping all scout fields and adding "revision": 3, "merged_from": "scout-sys", "music_domain": false (unless the text shows music) and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}, in lit/C10.json
- [X] T010 [US1] Add one screening row per supporting candidate (stage full_text, decision, reason with verification result and RP-074, claim_reason C10-R1) to lit/screening-C10.csv

## Phase 4: User Story 2 - counterevidence answered or conceded (P1)

Goal: Contrary evidence on exposed local serving and on-device retention is merged and the note concedes it.

Independent test: quickstart.md step 3; contract item 4.

- [X] T011 [P] [US2] Verify identity of POMACS (Crossref 10.1145/3788097; OpenAlex W7140879077; arXiv 2505.02502, title difference recorded), arXiv 2606.10173 (OpenAlex W7164154684) and Ollama in the Wild (arXiv 2609.07115; Crossref 10.1145/3777912.3839823 checked, key chosen by research R2); log each lookup tagged RP-074 in lit/search-log-C10.jsonl
- [X] T012 [P] [US2] Recompute sha256 of docs/pdf/arxiv-2505.02502.pdf (0d695f67...), docs/pdf/arxiv-2606.10173.pdf (2008d487...) and docs/pdf/arxiv-2609.07115.pdf (0fd5654b...) and record the comparison in sk-c10/r1-verify.json
- [X] T013 [US2] Read POMACS Abstract, Sec 1 (p. 1), Table I (p. 3) (320,102 services; 155,423 Ollama hosts; over 35% unauthenticated answers), arXiv 2606.10173 Abstract and Sec I (p. 1), and Ollama in the Wild Abstract and Sec 1 (152,137 cumulative IPs; 0.43-2.90% upgraded in place); decide Ollama in the Wild directness by the C10 rule and log it, in sk-c10/r1-verify.json
- [X] T014 [US2] Merge each passing contrary candidate into reasons[C10-R1].contrary with bearing, "revision": 3, "merged_from" ("scout-sys" for POMACS and arXiv 2606.10173, "scout-contra" for Ollama in the Wild), "music_domain": false and a verification block, in lit/C10.json
- [X] T015 [US2] Add one screening row per contrary candidate to lit/screening-C10.csv
- [X] T016 [US2] Rewrite reasons[C10-R1].argument_note in 4 sentences or fewer (research R5): (1) Kleppmann, Spiekermann and Cranor, Hoepman; (2) PAPILLON, LLM-Redactor (measured residual leakage, not the by-construction zero) and PoPETs; (3) entailment; (4) concede exposed local inference servers (POMACS and Ollama in the Wild as one finding; qualifier: loopback-bound, access-controlled serving) and weaker local models (PAPILLON 88.2 → 77.2); set argument_note_revision to 4, in lit/C10.json
- [X] T017 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C10.json

## Phase 5: Polish

- [X] T018 Check that every lookup from T005-T013 appears in lit/search-log-C10.jsonl (date, source, query, returned, examined, notes "RP-074") and every candidate in lit/screening-C10.csv
- [X] T019 Validate the JSON (parse), the CSV (constant column count) and the unchanged other reasons (diff against sk-c10/before.json) for lit/C10.json and lit/screening-C10.csv
- [X] T020 Run quickstart.md steps 1-6 and append the counts (counted / merged links / merged contrary / dropped, and whether SC-002 was met) under a "Results" heading in specs/rp-074-c10-r1-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on all merges) → Polish.
- Within US1: T005 and T006 in parallel; T007-T008 need T006; T009 needs T005-T008.
- Within US2: T011 and T012 in parallel (and in parallel with US1's T005-T006); T013 needs T012; T016 needs T009 and
  T014.

## Parallel example

- T005, T006, T011 and T012 touch different registries or files and can run together.

## Implementation strategy

MVP: US1 (verified supporting merges). Then US2 (contrary merges and note). Stop at "implemented, awaiting
re-review"; the lead re-reviews, counts and runs tools/integrate.py.

## Phase 6: Convergence

- [X] T021 Correct the LLM-Redactor C10-R1 finding per lit/review-round3-C10.json: NER redaction alone left a 15.3% combined (7.0% exact) PII leak (Tables 4-5); on implicit-identity prompts redaction left 95.0% and redaction plus rephrasing 94.1% combined leak, and routing 54% of those requests to a local 3B model brought it to 43.6% (Tables 5-6); 94% is a routing rate (Table 6), not answering ability; the 95% judge figure (Table 11) belongs to baseline and B, not A+B+C; note that Sec 8.1's "0.5% on implicit identity" conflicts with Table 5; set review_status and lead_fix, in lit/C10.json per FR-003 (contradicts)
- [X] T022 Rewrite the C10-R1 argument_note: LLM-Redactor numbers as in T021; PAPILLON 88.2 to 77.2 is the cost of redacting the query sent to the remote model (minimisation), not local-model weakness; local-model limits cited from LLM-Redactor (38% of code requests routed locally); keep 4 sentences, in lit/C10.json per FR-009 (contradicts)
- [X] T023 Apply the review's contrary and metadata fixes: Ollama in the Wild cache_file gets the docs/pdf/ prefix and its bearing notes that cloud and hosting networks dominate; POMACS records the four-versus-five author difference between versions; arXiv 2606.10173 limitations name the Google authors; PoPETs locator notes the published pagination (p. 273); set review_status on all five entries, in lit/C10.json per FR-004 (partial)
- [X] T024 Log the round-3 fix pass (tag RP-074) in lit/search-log-C10.jsonl and update the quickstart Results with counted versus pending status per the review, in specs/rp-074-c10-r1-evidence/quickstart.md per FR-012 (partial)

## Phase 7: Convergence

- [X] T025 Verify (Crossref identity, sha256 of the docs/pdf copy, locator read) and merge Kollnig et al., FAccT 2022 (doi:10.1145/3531146.3533116) as a C10-R1 contrary entry: the opt-in gate stopped IDFA sharing (26.0% to 0%) while tracker contacts before any user interaction stayed common (Sec 4.3.1-4.3.2), with merged_from "redteam-RP-147", revision 3, review_status "awaiting re-review", in lit/C10.json per redteam-C10.json R1 audit.missed_contrary (missing)
- [X] T026 Verify and merge Kollnig et al., PoPETs 2022 (doi:10.2478/popets-2022-0033) as a C10-R1 contrary entry (third-party tracking without consent widespread in about 24k apps, Abstract), same merge fields, in lit/C10.json per redteam-C10.json R1 audit.missed_contrary (missing)
- [X] T027 Narrow C10-R1 revised_text to the generation path (no provider request on the offline path; whole-application egress unmeasured while RQ10 traffic capture is deferred; local server safe only when loopback-bound) with a wording_log entry citing RP-147, in lit/C10.json per redteam-C10.json R1 verdict and must_answer (contradicts)
- [X] T028 Rewrite the C10-R1 argument_note so the architectural links (Kleppmann, Spiekermann and Cranor, Hoepman) are rationale without traffic measurement, PAPILLON is hybrid (transform before sending, not local-only), and the app-measurement base rate (Kollnig 2022a/b) is conceded; keep 4 sentences, in lit/C10.json per redteam-C10.json R1 audit.cherry_picking and overstated_links (contradicts)
- [X] T029 Record a redteam_response on C10-R1 answering every R1 audit item (missed_contrary x2, cherry_picking, overstated_links PAPILLON and LLM-Redactor, directness_disputes PoPETs, base_rate_comment), the verdict and must_answer, in lit/C10.json per redteam-C10.json R1 (missing)
- [X] T030 Add screening rows and a search-log line tagged RP-074 for the red-team pass and update the quickstart Results, in lit/screening-C10.csv, lit/search-log-C10.jsonl and specs/rp-074-c10-r1-evidence/quickstart.md per FR-012 (partial)

## Phase 8: Convergence

- [X] T031 Rework the RT1-02 answer and the C10-R1 revised_text: MG-292 tests (tests/gui/test_provider_studio.cpp: transport, host-lookup and network-object counters unchanged at startup, idle, settings edits and declined consent; source scan limits network objects to qt/llm.cpp and qt/netpolicy.cpp) are a partial in-process no-egress check, not a traffic capture; say "partly verified in process; no traffic capture"; answer_type b; wording_log entry, in lit/C10.json per review-round4-C10.json RT1-02 and code_fact_checks (contradicts)
- [X] T032 Rewrite the C10-R1 argument_note (rev 7): replace "whole-process egress is unmeasured" by in-process counters observe no transport attempt at startup, idle and settings edits while a traffic capture of a generation run and of components outside the guarded transport is missing; drop "(pending re-review)" for Kollnig; keep 4 sentences, in lit/C10.json per review-round4-C10.json argument_notes C10-R1 (contradicts)
- [X] T033 Correct RT1-07: LLM-Redactor became countable only with review-round4-C10.json (round 3 left finding_accurate "partly"); recode answer_type b, in lit/C10.json per review-round4-C10.json redteam_response_review RT1-07 (contradicts)
- [X] T034 Apply the Kollnig fixes: FAccT 2022 finding/bearing cite "pre-consent tracker contacts remained common" (4.0 to 4.7 partly Firebase restructuring, not ATT-caused); PoPETs 2022 finding says "potential violations including tracking before consent"; set round-4 review_status on both, in lit/C10.json per review-round4-C10.json contrary_reviews C10-R1 (partial)
- [X] T035 Set the LLM-Redactor C10-R1 review_status to the round-4 verdict (supports, direct, countable; finding matches Tables 4-6), in lit/C10.json per review-round4-C10.json links C10-R1 (partial)
- [X] T036 Update RT1-06: the node warrant no longer cites PAPILLON for "sends nothing" (rationale from Kleppmann et al. and Spiekermann and Cranor; PAPILLON and LLM-Redactor as measured hybrid pipelines), cross-referenced to RP-127, in lit/C10.json per review-round4-C10.json RT1-06 (partial)
- [X] T037 Append the round-4 note to C10-R1.note, log the pass (tag RP-074, round 4) in lit/search-log-C10.jsonl and update the quickstart Results with counts 6/3, in specs/rp-074-c10-r1-evidence/quickstart.md per FR-012 (partial)

## Phase 9: Convergence

- [X] T038 Remove 'awaiting re-review' from the RT1-03 and RT1-04 answers (reviewed in round 4, review-round4-C10.json), in lit/C10.json per review-round5-C10.json redteam_response_review.stale_strings (contradicts)
- [X] T039 State the MG-292 idle as a short idle (about 1 s; tests/gui/test_provider_studio.cpp:155) in C10-R1 revised_text and argument_note and add the client-side precision (MidiGenesis connects only to loopback or approved local endpoints, src/qt/netpolicy.cpp:112, 147-151, but does not check how the server is bound); wording_log entries, in lit/C10.json per review-round5-C10.json code_fact_checks (MG-292, loopback) and argument_notes C10-R1 (partial)
- [X] T040 Record a round-5 review_response on C10-R1 (answer_type per finding), set round-5 review_status on the Kollnig 2022a/2022b contrary entries, append the round-5 note, log the pass (tag RP-074, round 5) in lit/search-log-C10.jsonl and update the quickstart Results (6/3 unchanged), in lit/C10.json and specs/rp-074-c10-r1-evidence/quickstart.md per review-round5-C10.json and FR-012 (partial)
