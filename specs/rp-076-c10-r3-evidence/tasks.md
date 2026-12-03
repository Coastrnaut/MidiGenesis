# Tasks: Evidence C10-R3 (RP-076)

**Input**: specs/rp-076-c10-r3-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/c10-r3-merge.md,
quickstart.md)

**Paths**: relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`. Scratch work goes in
`C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c10/`.

**Tests**: none requested (research feature). Validation follows quickstart.md.

**Gate**: Phases 2+ start only after the lead's "proceed" (another agent is editing lit/C10.json). No git writes.

Format: `- [ ] T### [P] [US#] description path`.

## Phase 1: Setup

- [X] T001 Confirm the pre-merge snapshot of C10-R3 exists in sk-c10/before.json (counts: counted 4, direct 1, contrary 2), or write it from lit/C10.json
- [X] T002 [P] List the 5 candidates in lit/candidates/scout-sys/C10-R3.json with work_key, cache_file, cache_sha256, locator, verdict_proposed and directness in sk-c10/r3-candidates.txt

## Phase 2: Foundational (blocking)

- [X] T003 Re-read lit/C10.json just before editing; confirm "proceed" and that only C10-R3 will be touched by this feature in lit/C10.json
- [X] T004 Check for duplicates against every C10-R3 link and contrary entry, and record that AgentDojo is the benchmark Progent and CaMeL report on (not an independent replication) in sk-c10/r3-candidates.txt

## Phase 3: User Story 1 - a destination allowlist measured for an LLM agent (P1)

Goal: C10-R3 gains verified links, classed by mechanism, including one measured destination allowlist.

Independent test: quickstart.md steps 1, 2, 4 and 5.

- [X] T005 [P] [US1] Verify identity of Silent Egress (Crossref 10.1109/eit68936.2026.11670372; OpenAlex W7131819846; arXiv 2602.22450), AgentDojo (arXiv 2406.13352; OpenAlex W7128378279) and IsolateGPT (Crossref 10.14722/ndss.2025.241131; OpenAlex W4408749928; arXiv 2403.04960), bearer header from the key file, never printed; log each lookup tagged RP-076 in lit/search-log-C10.jsonl
- [X] T006 [P] [US1] Recompute sha256 of docs/pdf/arxiv-2602.22450.pdf (46212c27...), docs/pdf/arxiv-2406.13352.pdf (349884ff...) and docs/pdf/arxiv-2403.04960.pdf (1b5c4daa...) and record the comparison in sk-c10/r3-verify.json
- [X] T007 [US1] Correct AgentDojo's identity: replace the scout author list (Andriushchenko et al., another paper) with the resolved authors (Debenedetti, Zhang, Balunovic, Beurer-Kellner, Fischer, Tramèr), venue NeurIPS 2024 Datasets and Benchmarks; record the correction in verification.notes and the search log, in sk-c10/r3-verify.json
- [X] T008 [US1] Read Silent Egress Abstract, Sec 6.6 and Tables 6-7 (pp. 9-10), Sec 7.2 (p. 11) in docs/pdf/arxiv-2602.22450.pdf; confirm 480 runs, P(egress) about 0.89, prompt-layer defenses 57-100% egress, domain allowlist blocked all attempts, and the bypass caveats; class it "destination allowlist" in sk-c10/r3-verify.json
- [X] T009 [US1] Read AgentDojo Sec 4 defenses, Fig. 9 and text (pp. 8-9) in docs/pdf/arxiv-2406.13352.pdf; confirm the tool filter's 7.5% targeted attack success and the 17% failure case; class it "tool/capability allowlist"; if the finding is absent, drop the candidate, in sk-c10/r3-verify.json
- [X] T010 [US1] Read IsolateGPT Abstract, Sec I (pp. 1-2) and Sec VII overheads in docs/pdf/arxiv-2403.04960.pdf; confirm protection against the evaluated attacks and under 30% overhead for 75.73% of queries; class it "data-flow/isolation policy" in sk-c10/r3-verify.json
- [X] T011 [US1] Merge each passing supporting candidate into reasons[C10-R3].links keeping all scout fields (corrected identity fields excepted) and adding "revision": 3, "merged_from": "scout-sys", "music_domain": false, the mechanism class in context, and a verification block {identity_source, identity_ok, sha256_ok, locator_read, notes}, in lit/C10.json
- [X] T012 [US1] Add one screening row per supporting candidate (stage full_text, decision, reason with verification result and RP-076, claim_reason C10-R3) to lit/screening-C10.csv

## Phase 4: User Story 2 - allowlist bypasses and policy costs conceded (P1)

Goal: EchoLeak and the IFC-limits preprint sit in contrary; the note concedes the relay bypass.

Independent test: quickstart.md step 3; contract item 4.

- [X] T013 [P] [US2] Verify identity of EchoLeak (Crossref 10.1609/aaaiss.v7i1.36899; OpenAlex W7106483558; arXiv 2509.10540) and arXiv 2611.10395 (OpenAlex W7225712241); log tagged RP-076 in lit/search-log-C10.jsonl
- [X] T014 [P] [US2] Recompute sha256 of docs/pdf/arxiv-2509.10540.pdf (4f093953...) and docs/pdf/arxiv-2611.10395.pdf (1141fdd1...) in sk-c10/r3-verify.json
- [X] T015 [US2] Read EchoLeak Abstract, Sec 3 Steps 3-4 and Fig. 2 (pp. 2-3), mitigation table (p. 4) (CSP allowlist bypassed through an allowlisted relaying service; CVE-2025-32711) and arXiv 2611.10395 Abstract and Sec 1 (label-creep utility loss; Spearman up to 0.96) in sk-c10/r3-verify.json
- [X] T016 [US2] Merge each passing contrary candidate into reasons[C10-R3].contrary with bearing, "revision": 3, "merged_from": "scout-sys", "music_domain": false, mechanism class and verification block; add screening rows, in lit/C10.json and lit/screening-C10.csv
- [X] T017 [US2] Rewrite reasons[C10-R3].argument_note in 4 sentences or fewer (research R5): (1) Saltzer and Schroeder, Greshake; (2) measured blocking by tool-call/data-flow policies (Progent preprint, CaMeL, AgentDojo tool filter as one benchmark family; IsolateGPT) and by a domain allowlist (Silent Egress, one 7B model); (3) entailment; (4) concede the EchoLeak relay bypass (qualifier: allowlisted hosts must not proxy or redirect), the authors' bypass caveats and manipulation within allowed flows; set argument_note_revision to 4, in lit/C10.json
- [X] T018 [US2] Count the note's sentences and check that every work it names is counted (claim-evidence-matrix.csv) or merged by this feature; fix if not, in lit/C10.json

## Phase 5: Polish

- [X] T019 Check that every lookup from T005-T015 appears in lit/search-log-C10.jsonl (notes "RP-076") and every candidate in lit/screening-C10.csv
- [X] T020 Validate the JSON (parse), the CSV (constant column count) and the unchanged other reasons (diff against sk-c10/before.json plus the other C10 features' changes) for lit/C10.json and lit/screening-C10.csv
- [X] T021 Run quickstart.md steps 1-6 and append the counts (counted / merged links / merged contrary / dropped, and whether SC-002 was met) under a "Results" heading in specs/rp-076-c10-r3-evidence/quickstart.md

## Dependencies

- Phase 1 → Phase 2 (needs "proceed") → US1 → US2 (the note depends on all merges) → Polish.
- Within US1: T005 and T006 in parallel; T007 needs T005; T008-T010 need T006; T011 needs T007-T010.
- US2's T013-T014 can run in parallel with US1's T005-T006.

## Parallel example

- T005, T006, T013 and T014 touch different registries or files and can run together.

## Implementation strategy

MVP: US1 (verified supporting merges with the AgentDojo correction). Then US2 (contrary merges and note). If Silent
Egress fails verification, SC-002 is reported as unmet, not padded. Stop at "implemented, awaiting re-review".

## Phase 6: Convergence

- [X] T022 Add the Silent Egress caveats per lit/review-round3-C10.json: the 100% block is close to a design property (attacker domain chosen outside the list), a deny-list heuristic (redirect detection) also blocked 100%, so the result separates tool-time network controls from prompt-layer controls rather than default-deny from deny-listing; cite the numbers as arXiv v1 (the 6-page eIT version could not be checked); set review_status and lead_fix, in lit/C10.json per FR-014 (partial)
- [X] T023 Update AgentDojo: Table 5 gives 6.84% (text 7.5%) targeted success for the tool filter against 57.69% undefended; the filter is the LLM restricting itself, not a host-enforced policy; 17% is a stated share of cases; shares first and last authors with CaMeL; set review_status, in lit/C10.json per FR-003 (partial)
- [X] T024 Relabel CaMeL (arxiv:2503.18813) direct in C10-R3 under the C10 rule with lead_fix "directness per C10 rule (lead, round 3)"; set review_status on IsolateGPT, EchoLeak and the IFC-limits entry, adding to IFC limitations that the pipeline runs without an LLM and utility loss is a graph proxy, in lit/C10.json per FR-008 (partial)
- [X] T025 Rewrite the C10-R3 argument_note: IsolateGPT blocked the evaluated case-study attacks without loss of functionality, with under 30% overhead for 75.73% of queries cited as a cost; the Silent Egress caveat from T022; the policy results are one benchmark family with shared AgentDojo and CaMeL authorship; the IFC cost is a simulated proxy; keep 4 sentences, in lit/C10.json per FR-009 (contradicts)
- [X] T026 Log the round-3 fix pass (tag RP-076) in lit/search-log-C10.jsonl and update the quickstart Results, in specs/rp-076-c10-r3-evidence/quickstart.md per FR-012 (partial)

## Phase 7: Convergence

- [X] T027 Verify and merge Weichselbaum et al., CCS 2016 (doi:10.1145/2976749.2978363) as a C10-R3 contrary entry (94.68% of script-limiting CSP policies ineffective; 14 of the 15 most whitelisted hosts unsafe), the base rate behind EchoLeak, merged_from "redteam-RP-147", revision 3, awaiting re-review, in lit/C10.json per redteam-C10.json R3 audit.missed_contrary (missing)
- [X] T028 Extend the C10-R3 CaMeL contrary entry with its Sec 7 side channels (indirect dependency, one-bit exception leak, timing) after reading the cached PDF, in lit/C10.json per redteam-C10.json R3 audit.missed_contrary (missing)
- [X] T029 Verify and merge Zhan et al., Findings of NAACL 2025 (doi:10.18653/v1/2025.findings-naacl.395) as a C10-R3 supporting link (adaptive attacks bypassed all 8 model-level defenses, over 50% success), merged_from "redteam-RP-147", awaiting re-review, in lit/C10.json per redteam-C10.json R3 audit.cherry_picking (missing)
- [X] T030 Add to C10-R3 revised_text the proviso that no allowlisted host relays, redirects or serves attacker-controlled content (fails for most web host allowlists, Weichselbaum) and that it does not limit what reaches the accepted provider; state that MidiGenesis refuses redirects in code but that the allowlisted hosts' endpoints are unverified; wording_log entry, in lit/C10.json per redteam-C10.json R3 proposed_wording and must_answer (partial)
- [X] T031 Rewrite the C10-R3 argument_note: Progent and the AgentDojo filter are tool-call policies, not destination limits; only Silent Egress tests a destination allowlist; Weichselbaum base rate beside EchoLeak; CaMeL side channels; keep 4 sentences, in lit/C10.json per redteam-C10.json R3 audit.overstated_links and directness_disputes (contradicts)
- [X] T032 Record a redteam_response on C10-R3 answering every R3 audit item, the verdict and must_answer, add screening rows and a search-log line tagged RP-076, and update the quickstart Results, in lit/C10.json, lit/screening-C10.csv, lit/search-log-C10.jsonl and specs/rp-076-c10-r3-evidence/quickstart.md per redteam-C10.json R3 (missing)

## Phase 8: Convergence

- [X] T033 Replace the Weichselbaum base rate in C10-R3 revised_text with the host-allowlist figure (14 of the 15 most allowlisted script hosts had bypass endpoints; 75.81% of distinct policies allowlisted one; Abstract, Table 2), not 94.68% (which includes unsafe-inline); wording_log entry; rework RT3-01 and RT3-02 (answer_type b), in lit/C10.json per review-round4-C10.json claim_wording.r3_revised_text, RT3-01, RT3-02 (contradicts)
- [X] T034 Reword the Zhan et al. link: entailment states only that LLM agents keep exposing data-stealing paths under eight model-level defenses once attacks adapt, and that it does not test allowlists or data-flow policies; limitations add white-box optimisation on two open 7-8B agents (Vicuna-7B, Llama3-8B) and weaker results on 16 AgentDojo cases (App. B); locator adds Sec 3, Sec 5, App. B; round-4 review_status; update RT3-07, in lit/C10.json per review-round4-C10.json links C10-R3 (contradicts)
- [X] T035 Correct the CaMeL Sec 7 contrary finding and bearing: STRICT mode blocks the indirect-dependency channel and mitigates the one-bit exception channel (exceptions through tool data may remain), the timing example cannot run in the current interpreter, the authors do not exclude other side channels; rework RT3-05 (answer_type b), in lit/C10.json per review-round4-C10.json contrary_reviews arxiv:2503.18813 (contradicts)
- [X] T036 Rewrite the C10-R3 argument_note (rev 7): Weichselbaum 14 of 15 hosts / 75.81%; data-flow policies "remain exposed to side channels, which STRICT mode blocks or mitigates in two of three examples"; Zhan white-box on two open 7-8B agents, exposure persists, not that allowlists work; drop "(pending re-review)"; keep 4 sentences, in lit/C10.json per review-round4-C10.json argument_notes C10-R3 (contradicts)
- [X] T037 Fix the Weichselbaum limitations ("one built-in host plus any the user adds and approved private-network profiles, plus loopback", not a two-host allowlist), finding (add 75.81% and 41.65% of strict policies; 94.68% is any-reason bypass), round-4 review_status; align RT3-03, in lit/C10.json per review-round4-C10.json contrary_reviews C10-R3 and code_fact_checks (partial)
- [X] T038 Append the round-4 note to C10-R3.note, log the pass (tag RP-076, round 4) in lit/search-log-C10.jsonl and update the quickstart Results (8 countable, 6 direct), in specs/rp-076-c10-r3-evidence/quickstart.md per FR-012 (partial)

## Phase 9: Convergence

- [X] T039 Remove 'awaiting re-review' from RT3-04; set round-5 review_status on Zhan et al. (supports, direct, exposure premise only), Weichselbaum et al. and CaMeL Sec 7; record a round-5 review_response on C10-R3; append the round-5 note, log the pass (tag RP-076, round 5) and update the quickstart Results (8/6 unchanged), in lit/C10.json, lit/search-log-C10.jsonl and specs/rp-076-c10-r3-evidence/quickstart.md per review-round5-C10.json (partial)
