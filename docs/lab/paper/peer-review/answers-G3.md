# RP-179 answers, G3 (C01, C03, C18)

Applied 2026-12-04 from `peer-review/objections.md` (Group G3; for ethics-01 only the C03 part, the C19 part is G5's)
against `lit/review-round15-agents.json`, `-ethics.json`, `-hci.json` and `-mir.json`. Files changed: `lit/C01.json`,
`lit/C03.json`, `lit/C18.json`. Every changed text field has a `wording_log` entry; every objection has one
`redteam_response` item (C01 claim level in the new list `redteam_response.rp179`; C03 claim level in
`redteam_response.findings`; C03-R1 in its `redteam_response.findings`; C18 claim level in `redteam_response.responses`;
C01-R2 in its list).

| Objection | Claim/reason | Answer | Fields changed | New links (work_key, reason) | Contrary entries | Note |
|---|---|---|---|---|---|---|
| mir-03 | C01 | b | revised_claim | - | - | Claim now says music-trained generators (fine-tuned symbolic LLMs, trained text-to-MIDI models) are the stronger comparator class, left out by design because the project uses no music-trained model, and that nothing shows a plan beats them. |
| agents-01 | C01; C01-R3 | a+b | revised_claim; reasons[C01-R3].revised_text, links; reasons[C01-R1].contrary; reasons[C01-R3].contrary | doi:10.48550/arxiv.2305.12295 (Logic-LM, Findings of EMNLP 2023), C01-R3 (supports, indirect) | doi:10.48550/arxiv.2211.10435 (PAL), C01-R1; doi:10.48550/arxiv.2402.01817 (LLM-Modulo position), C01-R3 | Claim names the pattern (PAL; Logic-LM) and cites LLM-Modulo as a position against one-way translator-plus-solver pipelines, as the verifier required (not one class). Contribution limited to the music instance and its audit. R3 numbers from the verifier: 79.9% FOLIO, 32.6% AR-LSAT, near 100% synthetic; accuracy rose in early rounds, then stagnated. |
| agents-02 | C01-R2 | c | reasons[C01-R2].revised_text, links | doi:10.48550/arxiv.2305.13971 (Geng et al., EMNLP 2023), C01-R2 (supports, indirect) | - | Concession: no grammar-constrained arm; cells without an accepted plan (Qwen 44 of 118, Claude 2 of 111; verified manuscript.md:474-475) not classified as syntactic or semantic. Geng counts through its round-15 entry (supports), for the prevention side. |
| mir-05 | C18 | c | revised_claim | - | - | Not dropped (owner rule). Claim opens "Design proposal, not a supported finding:" and adds that no study of generated albums was found (referee keyword search) before "no album plan has been run (RQ18 ...)". The reasons already state only that counterparts are measurable in real collections; no reason deleted. |
| hci-07 | C18; C18-R3 | b | revised_claim; reasons[C18-R3].revised_text | - | - | Claim already said no user-chosen order profile. Now: classic-v1 is "a convention"; the check is advisory, never blocks export, but steers automatic sequencing (verifier: album.cpp:254, 603-699; ws_cli.cpp:1302-1320). R3: the layer checks only that one fixed, advisory template, a convention rather than a user choice. |
| ethics-01 (C03 part) | C03 | c | revised_claim | - | - | "Training-free" scoped to the engines (planner is a pretrained LLM with unknown training data); claim states LLM-written THEME/MOTIF pitch sequences reach the notes (137 of 183 replayed X8 plans, verified at the pin) and the only screen compares against a user-approved library, so memorised melodies are not screened. |
| ethics-02 | C03-R1 | c | reasons[C03-R1].revised_text, contrary | - | arxiv:2412.04100 (Missing Melodies), doi:10.5334/tismir.13 (Holzapfel et al. 2018), doi:10.5334/tismir.256 (Morreale et al. 2025), all C03-R1 | R1 keeps its "because" form and adds: encoded rules also exclude by construction what they do not describe (52 profiles, all Western popular, art and jazz idioms incl. bossa nova and Latin jazz; 12-TET pitch-class scales; functional tonality in key and chord-tone metrics; no tuning table or microtonal engine, only hand-drawn pitch bend; silent fallback to progressive_trance). Missing Melodies figures from the verifier (over 93% of researchers, not 88%). |

Totals: 7 objection answers recorded (b 2, c 4, a+b 1). New counted links 2 (C01-R3 Logic-LM; C01-R2 Geng et al.).
Contrary/context entries 5 (C01-R1 PAL; C01-R3 LLM-Modulo; C03-R1 Missing Melodies, Holzapfel, Morreale).
`python -I tools/test_integrate_redteam.py`: ok. `integrate.redteam_side` on the three files: 0 unanswered, no unknown
shapes. All three files parse as JSON (indent 1, LF, round-trip checked before editing).

## Not applied as decided (with reason)
- agents-01: the decision's "established translate-then-execute pattern (PAL, Logic-LM)" is applied; LLM-Modulo is
  cited only as a position against such pipelines, as the decision and the verifier (overstated grouping) require.
  It was verified under C04-R3 (partial), not under a C01 reason; it is added on C01-R3 as a contrary entry because
  the decision asks for it in C01. G4 may also add it to C04-R3.
- agents-01: PAL is "partial, indirect" in the verifier (crosses models; arithmetic, not music), so it is a context
  entry on C01-R1, not a counted link as the referee proposed. Its GSM-HARD gain is the verifier's 38.1 points, not
  "about 40".
- agents-02: the referee's statement that LM Studio's llama.cpp backend supports grammar or JSON-schema sampling was
  not verified (verifier note) and is not used. The optional no-spend classification of the 44 failed Qwen cells was
  not run (product/experiment work, outside this answer task).
- ethics-01: the "optional answer" (offline screen of the 137 motifs against a public melody corpus) was not run.
  The C19 part and manuscript sec 9 are G5 and the lead.
- ethics-02: Music for All (doi:10.18653/v1/2025.findings-naacl.258) not added: verifier verdict irrelevant (trained
  audio models' data bias; the referee's "152 surveyed music datasets" is false, it is 152 dataset papers).
- mir-05: the referee's "drop" is answered by concession and relabelling (owner rule), as decided. "99 hits" of the
  referee's keyword search is not repeated in the claim (only that the search found no generated-album study).
- hci-07: the referee's "a fixed convention checked on every album imposes a style choice" is overstated per the
  verifier (the check never blocks); the claim says it is advisory but steers automatic sequencing.

## Manuscript items for the lead (claim text the manuscript repeats, if any; line and fix)
- manuscript.md:914-916 (Appendix C.1, "For general-purpose LLMs without music training ..."): add that
  music-trained generators are the stronger comparator class, outside the comparison by design, with no evidence that
  plans beat them (mir-03).
- Section 2 / Appendix D and C.1 (agents-01, lead's manuscript row): add one sentence: outside music, LLM-written
  formal artefacts executed by a deterministic program are established (PAL, ICML 2023; Logic-LM, Findings of EMNLP
  2023; translation is the weak step: 79.9% and 32.6% executable on FOLIO and AR-LSAT); the LLM-Modulo position
  (ICML 2024) argues against one-way translator-plus-solver pipelines; our contribution is the music instance and its
  audit. Do not list the three as one pattern.
- manuscript.md:917-920 (C.1 grammar sentence) and sec 8: add Geng et al. 2023 for decoding-time prevention, and the
  concession that no constrained-decoding arm ran and the 44 failed Qwen cells (and 2 Claude) of X8
  (manuscript.md:474-475) were not classified as syntactic or semantic.
- manuscript.md:931 and 934 (C.2, "training-free procedural generators"; "training-free counterpoint generator" is a
  cited system and can stay): scope "training-free" to the engines; sec 1 "seeded engines write the notes" and sec
  3.2/sec 9 need the MOTIF channel (137 of 183 plans, Table G8c, manuscript.md:1846) as the lead's ethics-01 item.
- manuscript.md:211 and 1211 (sec 3.3 and E.3, "52 genre profiles"): add the cultural-scope sentence of C03-R1
  (Western popular, art and jazz idioms; 12-TET; functional tonality in key and chord-tone metrics; no microtonal
  engine, only hand-drawn pitch bend); sec 8 item 3 (manuscript.md:659) should say the genre fallback is silent
  (src/ai/ai.cpp:361 at the pin), not only a parser defect.
- manuscript.md:875 and 1977 (Table A1 album row; RQ18 row) and sec 6 (C18 blocked): call C18 a design proposal;
  describe classic-v1 as a fixed, advisory convention that never blocks export but steers automatic sequencing.

## Grade proposal after answers (A-D rubric in peer-review/claim-strength.md)

| Claim | Before | After | Basis |
|---|---|---|---|
| C01 | B | B | Every reason keeps counted links (R2 gains Geng, R3 gains Logic-LM, both indirect: R2 2/5, R3 1/5 direct/counted); R2 and R3 carry concessions and the claim names its comparative evidence as two preprints; all three G3 majors on C01 answered. Not C: the claim is a scoped expectation with counted evidence, not stated as design rationale. Referees proposed C; mechanically B. |
| C03 | B | B | No counted link added or removed (R4 still 0 direct, so not A); ethics-01 and ethics-02 now conceded in the claim and R1, so no major objection unanswered (ethics-04 and ethics-08 are the lead's manuscript items). |
| C18 | C | C | Now explicitly a design proposal; R3 still has no direct counted link; mir-05 and hci-07 answered; ethics-04 is the lead's manuscript item. |
