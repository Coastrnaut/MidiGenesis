# Quickstart: validate RP-074 (C10-R1)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][0];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R1 with merged entries marked `scout-sys` or `scout-contra`.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R1 lit/screening-C10.csv` shows one row per candidate; `grep RP-074 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R2..R4 are unchanged by RP-074 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results

Run 2026-12-03 (RP-074 implement):

- Candidates: 5 of 5 screened (SC-001); 0 dropped; 0 duplicates.
- Counted (unchanged, from the matrix): 4 links (1 direct, PAPILLON); 2 contrary.
- Newly merged links, awaiting re-review: 2, both direct (LLM-Redactor arXiv 2604.12064; PoPETs
  doi:10.56553/popets-2026-0015).
- Newly merged contrary, awaiting re-review: 3 (POMACS doi:10.1145/3788097; arXiv 2606.10173; Ollama in the Wild, key
  moved to doi:10.1145/3777912.3839823, directness relabelled direct, merged_from scout-contra).
- SC-002 met: 6 counted plus merged supporting links, 3 direct (1 counted, 2 merged).
- Steps 1-6 pass: sha256 equal for all 5; every merged entry has `music_domain` false and revision 3; note 4 sentences,
  `argument_note_revision` 4; 5 screening rows and 4 log lines tagged RP-074; CSV 7 columns throughout; C10-R2..R4 and
  claim-level fields unchanged.
- Corrections: LLM-Redactor and POMACS locator pages; LLM-Redactor's by-construction zero no longer worded as a
  finding; POMACS "without authentication by default" dropped (not in the abstract).
- Status: implemented, awaiting re-review.

## Results (round-3 review fixes, 2026-12-03)

- Applied lit/review-round3-C10.json to C10-R1. LLM-Redactor finding corrected: 15.3% is the combined leak of NER
  redaction alone (7.0% exact); on implicit-identity prompts redaction left 95.0% and redaction plus rephrasing 94.1%,
  and local routing of 54% of requests brought it to 43.6%; 94% is a routing rate; the 95% judge figure is not for
  A+B+C; the Sec 8.1 "0.5%" conflicts with Table 5, which is cited.
- PAPILLON 88.2 to 77.2 reattributed to redaction of the remote query (counted link counterevidence, contrary entry,
  argument note); local-model limits now cited from LLM-Redactor (38% of code requests routed locally).
- Contrary and metadata fixes: Ollama in the Wild cache_file `docs/pdf/arxiv-2609.07115.pdf` and cloud-network
  bearing; POMACS four versus five authors; 2606.10173 Google LLC authors; PoPETs p. 273.
- Status per the review: 6 countable links, 3 direct (PAPILLON, PoPETs, LLM-Redactor); all five merged entries carry
  `reviewed: ...` review_status; note 4 sentences, `argument_note_revision` 5; 1 log line tagged RP-074 (round 3).

## Results (red team RP-147, 2026-12-03)

- Verdict narrow accepted. `revised_text` now covers the offline generation path only; whole-application egress is
  stated as unmeasured (RQ10 traffic capture deferred) and loopback binding is a condition (wording_log entry).
- Merged as contrary, `merged_from` "redteam-RP-147", revision 3, awaiting re-review, after own verification
  (Crossref identity, sha256 equal to the red-team hash, locator read): Kollnig et al. FAccT 2022 (IDFA 26.0% to 0%,
  pre-interaction tracker domains 4.0 to 4.7, Sec 4.3.1-4.3.2) and Kollnig et al. PoPETs 2022 (tracking without
  consent widespread, Abstract); both indirect by the C10 rule.
- `redteam_response` RT1-01..RT1-09 answers the opposing argument, must_answer (conceded: unverified), both missed
  contrary items, cherry-picking (architectural links are rationale only), PAPILLON (hybrid), LLM-Redactor (fixed in
  round 3), PoPETs directness (kept direct, scope limited) and the base rate.
- Counted: 6 links, 3 direct (unchanged); note 4 sentences, `argument_note_revision` 6; 2 screening rows and 1 log
  line tagged RP-074.

## Results (round 4, review-round4-C10.json, 2026-12-03)

- Counted per the round-4 review: 6 links, 3 direct (LLM-Redactor counts from round 4; round 3 had left its finding
  "partly" accurate, so RT1-07's earlier attribution was corrected and recoded b).
- RT1-02 reworked (answer_type b): the MG-292 tests (tests/gui/test_provider_studio.cpp) are a partial in-process
  no-egress check (counters unchanged at startup, idle, settings edits and declined consent; source scan of network
  objects), not a traffic capture; revised_text says "checked only in process ... and not by traffic capture"
  (wording_log).
- Kollnig 2022a finding: 4.0 to 4.7 cited as "pre-consent tracker contacts remained common" (Firebase restructuring,
  not ATT-caused); Kollnig 2022b: "potential violations". Both reviewed, indirect.
- argument_note rev 7, 4 sentences, no pending markers; 1 log line tagged RP-074 (round 4).
- Evidence checklists are reviewer-owned and stay unticked (documented default: proceed, as in earlier rounds).
- Round 5 (review-round5-C10.json): MG-292 idle stated as short (about 1 s); client-side loopback enforcement named
  (netpolicy.cpp:112, 147-151); RT1-03/04 stale status removed; argument_note rev 8; counts unchanged 6 countable, 3 direct.
