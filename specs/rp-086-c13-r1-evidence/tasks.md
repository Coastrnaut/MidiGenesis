# Tasks: Evidence C13-R1 (RP-086)

**Input**: specs/rp-086-c13-r1-evidence/ (spec.md, plan.md, research.md, data-model.md, contracts/merge-record.md, quickstart.md)
**Prerequisites**: Phase B only after the lead's "proceed" (another agent edits lit/C13.json).
Paths are relative to `docs/lab/paper/` unless they start with `specs/` or `docs/pdf/`.
Format: `- [ ] T### [P] [US#] description path`. No test tasks beyond the quickstart checks (research-only).
Scratch: C:/Users/rpanc/AppData/Local/Temp/claude/86cb68cd55a1d0bc/11a82ecd-8dae-4e3c-9afd-47feb53dc079/scratchpad/sk-c13/

## Phase 1: Setup
- [X] T001 Create the scratch subdir sk-c13/r1/ for extracted PDF text and registry responses (never inside the repo)

## Phase 2: Foundational
- [X] T002 After "proceed", re-read lit/C13.json (state at or after commit f274dff4) and save a snapshot of C13-R1 (links: Lerch et al. 2025, Yang and Lerch 2020, Theis et al. 2016; contrary: Sequence Tutor, Jazz Transformer; argument_note) to sk-c13/r1/pre.json

## Phase 3: User Story 1 - Evidence complete and verified (P1)
Goal: each of the 3 scout works verified and merged into C13-R1 links, or dropped with a logged reason.
Independent test: quickstart.md steps 1-3.
- [X] T003 [P] [US1] Identity via Crossref (plain User-Agent `MidiGenesis-research/0.1`) for doi:10.1007/s10994-023-06309-w (Yin et al., Machine Learning 112) and doi:10.1007/s10844-013-0249-4 (Urbano, Schedl and Serra, JIIS 41(3)); compare title, authors, year, venue with lit/candidates/scout-eval/C13-R1.json; one line each in lit/search-log-C13.jsonl with notes starting "RP-086"
- [X] T004 [P] [US1] Identity via OpenAlex (bearer header from C:/GIT/MidiGenesis/openalex_key, never printed; `select=` fields) for arXiv 2503.16669 / W4417150325 (Huang et al. 2025); record any published version; log the call in lit/search-log-C13.jsonl
- [X] T005 [P] [US1] Recompute sha256 and compare: docs/pdf/arxiv-2503.16669.pdf = 773472cc847c856766e9c5bc0e5dd0d251a37d667c4bf72840a0afeade360fb7; docs/pdf/doi-10.1007_s10994-023-06309-w.pdf = 65509fcdd9dea45e3b6dffdc7ab3d711004384c9d0e873cc6feea722eae3fdc1; docs/pdf/urbano2013-jiis.pdf = 02015c13742f5550912903c9b07ef98608c86875b3e7b245715810b000dd0cd2
- [X] T006 [US1] Extract text with pdftotext into sk-c13/r1/ and read each locator: Huang et al. Abstract, Sec. 2.1, Sec. 3 Table 1, Sec. 4 Table 2 (FAD tau 0.14, MAD tau 0.62); Yin et al. Sect. 1 (p. 1787) and Sect. 3 (p. 1792); Urbano et al. 2013 Sec. 3.3, Sec. 4 opening, Sec. 4.1 (manuscript pp. 8-9). Correct findings if needed (<= 2 sentences, quotes < 15 words)
- [X] T007 [US1] Duplicate check of every work_key, DOI and arXiv ID against all C13-R1 links and contrary items in lit/C13.json
- [X] T008 [US1] Merge the verified works into C13-R1.links: keep every candidate field, set "revision": 3, "merged_from": "scout-eval", "music_domain": true, add "verified" {identity, hash_match, locator_read, date}; keep scout directness as proposals (Huang direct, Yin direct, Urbano 2013 direct) and keep Huang's partly contrary MAD result in its "counterevidence" field; Yin and Urbano 2013 limitations state "reasoned position / survey, not a measured correlation"; no work in both lists
- [X] T009 [US1] For any candidate failing T003-T007, do not merge; record the reason for T012

## Phase 4: User Story 2 - Argument note follows from counted evidence (P1)
Goal: C13-R1.argument_note, at most 4 sentences, strongest contrary conceded.
Independent test: quickstart.md step 4.
- [X] T010 [US2] Rewrite C13-R1.argument_note in lit/C13.json per research.md D5: counted Lerch et al., Yang and Lerch, Theis et al.; merged Huang et al. and Yin et al. named as awaiting re-review; concede Jazz Transformer and Sequence Tutor (directional agreement in narrow settings); conclude diagnostics, not universal quality measures
- [X] T011 [US2] Check the note names only C13-R1 links or contrary items, has <= 4 sentences and does not say metrics are unrelated to quality

## Phase 5: Logging (P1, part of FR-005)
- [X] T012 [US1] Append one screening row per candidate (3) to lit/screening-C13.csv: stage=full_text, decision include|exclude, reason, claim_reason=C13-R1
- [X] T013 [US1] Confirm every T003-T004 registry call has a line in lit/search-log-C13.jsonl tagged RP-086

## Phase 6: Polish
- [X] T014 Run quickstart.md steps 1-6 and fix any failure in the three lit files only; note that checklists/evidence.md stays open for the independent reviewer
- [X] T015 Validate lit/C13.json parses, C13-R1 still has its 3 counted links and 2 counted direct; status for the lead: "implemented, awaiting re-review"

## Dependencies
T001 → T002 → T003, T004, T005 (parallel) → T006 → T007 → T008/T009 → T010 → T011 → T012 → T013 → T014 → T015.
US2 depends on US1's merge decisions. Sibling features RP-087..RP-089 edit other reasons of lit/C13.json: run their
write steps sequentially, re-reading the file before each write.

## Parallel example
T003, T004 and T005 touch different sources (Crossref, OpenAlex, local hashes) and can run together.

## Implementation strategy
MVP = US1 (verified merges); then the note (US2); logging and polish close the feature.

## Phase 7: Convergence
- [X] T016 Update the Huang et al. 2025 C13-R1 link (limitations, music_domain, counterevidence): audio text-to-music, distribution-level embedding metrics, 7 systems so tau is fragile (FAD 0.14 p 0.77, MAD 0.62 p 0.07 although the authors call it significant), ties (19-25%) discarded; directness stays direct under the C13 rule per review-round3-C13 Huang link (partial)
- [X] T017 Set Yin et al. 2023 C13-R1 link directness to indirect (reasoned position in Sect. 1/3, not a measurement; music_domain symbolic music generation) per review-round3-C13 Yin link (contradicts)
- [X] T018 Set Urbano et al. 2013 C13-R1 link directness to indirect (survey drawing on Text IR) and fix the locator/finding: Sec. 4.1 holds the measure-agreement and user-noticeability points, Sec. 4.4 holds construct validity (little system/user-measure correlation) per review-round3-C13 Urbano 2013 link (contradicts)
- [X] T019 Rewrite C13-R1.argument_note: drop "awaiting re-review"; say Huang et al. rank seven audio systems with distribution-level metrics (FAD p 0.77, MAD p 0.07) and are not symbolic; Yin et al. state a position; lead the counterevidence with Huang's MAD tau 0.62, then Jazz Transformer and Sequence Tutor per review-round3-C13 argument_notes C13-R1 (partial)
- [X] T020 Replace the stale C13-R1 note ("Two direct works; Sturm ... not read") with the current counted/direct state per review-round3-C13 claim_wording.stale_fields (partial)
- [X] T021 Record the C13 directness rule on the reason (direct = finding measured on symbolic music or on music generation; Huang 2025 direct, Urbano 2013 and 2011 indirect, applied consistently with RP-089) per review-round3-C13 Urbano 2011 note (missing)

## Phase 8: Convergence (red team RP-150)
- [X] T022 Verify (identity via DataCite/Crossref since OpenAlex returned 429, sha256 of docs/pdf copy, locator read) and merge into C13-R1.contrary with merged_from "redteam-RP-150", revision 3, review_status "awaiting re-review": Lehmkuhl et al. 2025 (arXiv 2511.07268, direct symbolic), Grotschla et al. 2025 (ICASSP, direct audio), MuQ-Eval (arXiv 2603.22677, audio), Gui et al. 2024 (ICASSP, direct audio, incl. per-song FAD) per redteam-C13 R1 missed_contrary 1-4 (missing)
- [X] T023 Record Zhang et al. 2026 (side b, genre shortcut) for R1 in redteam_response and merge it under C13-R2 (RP-087) per redteam-C13 R1 missed_contrary 5 (missing)
- [X] T024 Set the Lerch et al. survey and Yang and Lerch R1 links to indirect (positions, not measurements; consistent with the C13 directness rule; the round-3 review's count of them as direct was inconsistent with its own rule) per redteam-C13 R1 directness_disputes (contradicts)
- [X] T025 Narrow C13-R1 revised_text (conceded): hand-crafted metrics are designed for selected constructs, none shown to stand for overall quality, capture must be checked per metric (X6 partly); distribution-level metrics ranked systems as listener panels did within one corpus, which does not license judging individual pieces; status conceded; wording_log entry per redteam-C13 R1 verdict and proposed_wording (contradicts)
- [X] T026 Rewrite C13-R1.argument_note: drop "each MidiGenesis metric as a measure of its own construct"; Huang n = 7; answer must_answer with the system-level vs per-piece distinction (MidiGenesis compares individual candidates; per-piece agreement shown only for learned audio evaluators, utterance SRCC 0.838, and per-song FAD; no symbolic per-piece validation); replace the Jazz Transformer rebuttal with Lehmkuhl, Grotschla, Huang MAD per redteam-C13 R1 overstated_links, cherry_picking, must_answer (partial)
- [X] T027 Add C13-R1.redteam_response answering every R1 audit item, the verdict, must_answer and base_rate_comment; append screening-C13.csv rows and search-log-C13.jsonl identity lookups (OpenAlex 429, DataCite/Crossref) per reconcile-brief "How to answer findings" (missing)

## Phase 9: Convergence
- [X] T028 Update the C13-R1 note to the red-team state: 6 countable links, 1 direct (Huang et al. 2025, audio) after the RP-150 directness correction; the one direct symbolic metric-vs-listener study (Lehmkuhl et al. 2025) is contrary (system-level rank agreement) per T024 and FR-006 (contradicts)
- [X] T029 Confirm Zhang et al. 2026 is merged as a C13-R2 link by RP-087 (cross-feature check) per T023 (partial)

## Phase 10: Convergence (review-round4-C13)
- [X] T030 Correct the Lehmkuhl et al. 2025 contrary finding (only FMD reproduced the listener order of the four custom MAESTRO models; KLD and OA each swapped one adjacent pair; with Moonbeam OA ranked it best and KLD worst while listeners put it third of five; five listeners, no test) and note that KLD/OA are hand-crafted-feature metrics per review-round4-C13 contrary_reviews arxiv:2511.07268 (contradicts)
- [X] T031 Correct the Grotschla et al. 2025 contrary finding (every FAD variant ordered 12 systems in the direction of 7,800 listener preference comparisons, weakly for VGGish/EnCodec, about -0.85 for music-trained CLAP; Riffusion, not the preferred system, was usually last; CLAP scores tracked text-alignment judgements) and widen the bearing to system-level ranking in general per review-round4-C13 contrary_reviews arxiv:2506.19085 (contradicts)
- [X] T032 Add MuQ-Eval limitations (5-fold CV stratified by system, so in-distribution; insensitive to pitch-shift and tempo-stretch distortions) and bearing as a learned per-sample evaluator; fix Gui R1 verified.locator_read to Sec. 4.4 and Fig. 5 with within-test-set per-song PCCs up to about -0.6 to -0.7 per review-round4-C13 contrary_reviews arxiv:2603.22677 and arxiv:2311.01616 (partial)
- [X] T033 Rewrite C13-R1 argument_note and note: wider system-level concession, per-piece answer carrying the weight, "no symbolic per-piece validation was found"; add a review_round4 entry to redteam_response per review-round4-C13 argument_notes C13-R1 (partial)

## Phase 11: Convergence (review-round5-C13)

- [X] T034 Correct the Lehmkuhl et al. 2025 contrary finding, entailment, locator and limitations: OA swapped 155M/950M (listener gap 0.31), KLD the two smallest (0.02); FMD order rests on 176.40 vs 176.80 and App. C Table 4 (176.38) reverses it; FMD places Moonbeam fourth, after re-reading Table 1 and Table 4 per review-round5-C13 issue 1 (contradicts)
- [X] T035 Reword C13-R1.revised_text from 'in the same order as listener panels' to 'roughly in the order of listener panels (symbolic piano: one of three metrics exactly, over four models; audio: correlations from weak to strong)' with a wording_log entry per review-round5-C13 issue 2 (contradicts)
- [X] T036 Correct the Grotschla et al. 2025 contrary finding ('correlated ... in the expected direction', VGGish/EnCodec about -0.3 to -0.5, not significant with 12 systems), context (7,800 + 7,800 split), entailment and bearing after reading Fig. 5 on the rendered page per review-round5-C13 issue 4 (contradicts)
- [X] T037 Rewrite the Lehmkuhl/Grotschla clause of C13-R1.argument_note (narrow margin, one swap each; correlated in the expected direction, strongly only for music-trained CLAP) and raise argument_note_revision to 7 per review-round5-C13 issue 5 (partial)
- [X] T038 Annotate RT1-03 and RT1-05 responses as superseded by review-round4-C13 (see RT1-14), keeping the old text, per review-round5-C13 issue 10 (partial)

## Phase 12: Convergence (RP-150 T014 OpenAlex rerun)

- [X] T039 Record the OpenAlex single-work identity (bearer key, 2026-12-04) for the R1 red-team merges first checked on DataCite/Crossref only (Lehmkuhl W4416159176, Grotschla W4408345698, MuQ-Eval W7140290433, Gui W4392902957), add OpenAlex IDs to the Lerch et al. (W4414437029) and Yang and Lerch (W2898827701) links, record cache_file/source_url for links that had only cache_sha256 (hash recomputed), and log the lookups in lit/search-log-C13.jsonl per FR-005 identity rule and redteam-C13 openalex_rerun_t014 (partial)
