# Verification trace: RP-082 (C12-R1)

Date 2026-12-03. Backups of the three C12 lit files before the edit: scratch `sk-c12/backup-rp082/` (C12.json sha256
af1be7b8..., search log f5839c0e..., screening 10581675...). Existing C12-R1 keys before merge: arxiv:2305.05176,
arxiv:2407.01502, doi:10.18653/v1/2025.findings-acl.1274, arxiv:2503.04697, arxiv:2511.17006 (links); arxiv:2305.05176,
arxiv:2511.17006 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext` from the `docs/pdf/` files; each sha256 recomputed and compared with the scout's
`cache_sha256` (7/7 match). Identity via OpenAlex (bearer header) and Crossref; queries logged in
`lit/search-log-C12.jsonl` with notes `RP-082 verify`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| arxiv:2609.28585 | OpenAlex W7214298595, arXiv v2, 7 authors match | arxiv-2609.28585.pdf | match | Abstract, Sec 1, Sec 7.1 (Fig. 6), Finding 3 | include, direct | links | Finding corrected: containment is 41/41 retained traces in offline replay under 3 presets by four invariants (token budget, growth monitor, recursion cap, cost breaker); 17 of 95 repos with a verified safeguard, 1 bounding cost |
| arxiv:2502.02542 | OpenAlex W4407186872, arXiv v5 (Sep 2026) | arxiv-2502.02542.pdf | match | Abstract (13x, 46x, 12x on FreshQA, SQuAD, MuSR; answers still correct); Table 6 present | include, direct | links | Limitation added: adversarial setting |
| doi:10.18653/2026.findings-emnlp.363 | Crossref + OpenAlex W4415020634 (Findings EMNLP 2026); twin arXiv 2505.13778 | arxiv-2505.13778.pdf | match | Abstract, Sec 1 (94.7% detection) | include, indirect (scout: direct) | links | "Hidden tokens dominate cost" is the authors' motivation, not a measurement; reworded. Tests auditing of provider counts, not caps |
| doi:10.1109/hpca68181.2026.11408569 | Crossref + OpenAlex W7133534962 (HPCA 2026); twin arXiv 2506.04301 v2 | arxiv-2506.04301.pdf | match | Sec III-A Fig. 4 (9.2x more LLM calls than CoT), Fig. 7 (broader heavier-tailed latency), Sec IV-A Fig. 14 (outliers using the full iteration budget drive p95) | include, direct | links | Locator refined to arXiv sections; OpenAlex first author "Junsu Kim" differs from Crossref and PDF "Jiin Kim" (Crossref kept) |
| doi:10.18653/v1/2023.emnlp-main.614 | Crossref + OpenAlex W4389519066 (EMNLP 2023); twin arXiv 2305.13707 | arxiv-2305.13707.pdf | match | Sec 1; Sec 4.1, Fig. 2 (up to 5x more tokens for the same content) | include, indirect | links | Price heterogeneity only |
| arxiv:2609.38699 | OpenAlex W7216595965, arXiv v1; NeurIPS 2026 MATH-AI workshop (PDF footer) | arxiv-2609.38699.pdf | match | Abstract and Sec 1 (strict vs advisory cap; 19,200 replayed traces, one model) | include as contrary only | contrary | Deviation from research D4: as R1 support it fails the why test (measures enforcement choice, not model self-bounding). Identity and hash row reused by RP-085 |
| arxiv:2412.21187 | OpenAlex W4405957960 (ICML 2025 per OpenAlex), arXiv v2 read | arxiv-2412.21187.pdf | match | Sec 1, Fig. 1(a) (1,953% more tokens on 2+3) | include, indirect | contrary (scout-contra) | Scout said "preprint"; OpenAlex lists ICML 2025, recorded in `version` |

Directness: no counted link label was changed; L1 (arxiv:2503.04697) remains the counted direct link, so no
`no_direct_search` is needed. All merged items: `music_domain: false`, `review_status: "awaiting re-review"`.

Argument note rewritten (revision 4, 4 sentences): costs large and heterogeneous (FrugalGPT, Kapoor; HPCA pending);
models do not bound their own spend (Han, L1; OverThink, Persistent Billable State pending); hence caller-side
accounting and caps; concessions (max_tokens, BATS App. C.1, overthinking, Budget Boundary Effects).

Counts: counted 4 (1 direct), unchanged; merged 5 links (3 direct, 2 indirect) and 2 contrary entries, all awaiting
re-review.

Checklist `checklists/evidence.md` (0/20 checked) stays open for the independent reviewer, per the lead's standing
decision; implementation proceeded.

**Status: implemented, awaiting re-review.**

## Round 3 (review-round3-C12, lead decisions of 2026-12-03)

The reviewer confirmed all 5 merged links (supports) and both merged contrary entries; `review_status` set accordingly.
Fixes applied in `lit/C12.json` (backup `sk-c12/backup-r3/`):

| Item | Fix |
|---|---|
| arxiv:2609.28585 | entailment: maximum under attack; host-side caps contained every replayed attack (offline replay) |
| arxiv:2502.02542 | entailment: no caller-side cap tested |
| CoIn (doi:10.18653/2026.findings-emnlp.363) | Fig. 1 read (reasoning tokens often exceed answer tokens by an order of magnitude); entailment limited to "billed cost is large and opaque"; stays indirect |
| HPCA | latency and GPU compute on local serving, not provider dollars |
| Budget Boundary Effects (contrary) | unusable prefix worded as the declared completed-only rule (Sec 2: "a declared terminal rule"); equal-compute caveat; advisory overshoot; stays contrary-only in R1 |
| Do NOT Think That Much (contrary) | year 2025, ICML 2025, OpenAlex W4405957960 |
| Argument note | revision 5: containment attached only to the persistent-billable-state study; OverThink only decoy blow-ups; no "pending re-review" |

Counts after review: **counted 9 (4 direct)**. BATS stays partial.

**Status: round-3 fixes applied.**

## Red team RP-149 (2026-12-03)

Input: `docs/lab/paper/evidence/literature/redteam-C12.json`, C12-R1 verdict **stands**. Every merged work verified here (identity, sha256 of
`docs/pdf/<file>` against the red team's `cache_sha256`, locator read in our own pdftotext extraction).

| Work | Role | Identity | sha256 | Locator read |
|---|---|---|---|---|
| arxiv:2611.26172 Budget Internalization | contrary | OpenAlex W7237195458 | match | Table 2 (truncation 100/100/95/66.67/33.33/6.67% at 2k-64k), App. Table 8 (AIME 0.00-78.33%) |
| arxiv:2604.07931 Robust Length Prediction | contrary | OpenAlex W7153279935 | match | Sec 2.1 paragraph (red team said 2.2), max/median 1.98-4.03x |
| arxiv:2507.02076 Reasoning on a Budget | link | DataCite (OpenAlex: no record, then 429) | match | Sec 3.1, Fig. 2 long tail over budget |
| arxiv:2607.05316 How Much is Left? | contrary | OpenAlex W7167622760 | match | Abstract; probe error 0.57-0.88 of baseline |

Findings answered (full text in `redteam_response` on C12-R1): both missed contrary merged; OverThink and Persistent
Billable State flagged adversarial maxima; "or the provider" dropped; FrugalGPT routing conceded as an alternative; HPCA
direct for heterogeneity, indirect for spend; base rate accepted; proposed wording adopted (`wording_log`); must_answer
conceded as unmeasured (per-request caps are defaults: Claude 8,192 after MG-375 cut-offs at 4,096, `src/ai/model_parameters.cpp`;
cap-hit rate not reported) and added to `gaps`.

Counts after merge: counted links unchanged (9 counted, 4 direct) until re-review; 1 new link and 3 new contrary entries
awaiting re-review (links 11, contrary 7). `argument_note_revision` 6, 4 sentences.

## Round 4 (review-round4-C12, 2026-12-03)

| Item | Fix (own reading) |
|---|---|
| arxiv:2507.02076 | counted (round-4 verdict supports, direct) |
| arxiv:2611.26172 | locator Sec 2.3 (Table 2, Fig. 4) + App. D Table 8; budget forcing +8.9 pp AIME, +56.2 pp GPQA, +14.5 pp LCB-v6 at 4K added; "billed" labelled our inference |
| arxiv:2604.07931 | context: 10 frozen prompts per setting, 100 generations each (App. A.4), T=0.8; 16 samples is the noise-ratio summary |
| arxiv:2607.05316 | locator Sec 3, Fig. 2, App. B.1; black-box prompt-only predictors exist (abstract cites nonlinear statistical prediction) |
| revised_text | reviewer's proposal adopted ("charged up to the cap unless an answer is forced") |
| argument_note | revision 7, 4 sentences; no pending markers |
| redteam_response | `answer_type` on all 11 items (c,c,c,b,c,c,c,b,c,a,c) |
| no_direct_search | added |
| search-log | corrected line appended for 2607.05316 (Sec 3); earlier line kept |

Never-break-counting check (integrate.py rule: revision >= 3 needs source_url and cache_sha256; all need access full_text):
0 failures across C12. Counts: **counted 10, 5 direct** (two direct links are adversarial maxima).

## Round 5 (review-round5-C12, 2026-12-03)

- `revised_text`: round-5 reviewer wording ("leaves calls cut off and charged up to the cap, without an answer unless one
  is forced at the cap"); wording_log entry.
- Budget Internalization entailment: forcing recovers only part (AIME 4K +8.9 pp from 1.11%, far below 78.33% at 64K;
  GPQA 4K +56.2 pp); prompt-stated budgets largely ignored (App. B).
- 2607.05316: "nonlinear methods" as the paper says; prompt-only predictors cited to Robust Length Prediction Sec 3.2;
  argument_note revision 8 uses the reviewer's attribution.
- redteam_response: TALE (Han et al.) answered item by item (c); stale "awaiting re-review" actions on items 0, 9, 10
  updated; `no_direct_search` names search-log-redteam-C12.jsonl. One search-log line appended.

Counts (reviewer simulation): C12-R1 counted 10, direct 5; unchanged.
- Round-5 converge follow-up: redteam_response items 0 and 10 corrected to the same readings.

## Round 6 (review-round6-C12, 2026-12-03)

- docs/pdf/2611.26172.pdf sha256 01804e20... re-computed (match); App. Table 7 read (pdftotext): AIME base / forcing
  0.56% / 9.44% at a 4,216-token total cap; GPQA 4.04% / 60.27% at 4,112; GPQA base 78.28% at 64K (65,552).
- Budget Internalization entailment (W1), C12-R1 argument_note revision 9 (W1b), redteam_response[0] (W1c, plus the
  lead clause "recovers part of the loss, little on AIME and most on GPQA" for consistency) replaced verbatim;
  locator adds App. Table 7; `round6_fix` recorded; wording_log entries with previous wording.
- Never-break-counting check: every counted C12-R1 link keeps `access` "full_text"; three revision<3 links
  (2305.05176, 2407.01502, TALE) carry no `source_url` (pre-existing; they count via the revision<3 rule).
- Counts (integrate.py simulation with review-round6-C12): C12-R1 counted 10, direct 5; unchanged.
