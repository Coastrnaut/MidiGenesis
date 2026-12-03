# Quickstart: validate RP-077 (C10-R4)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][3];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R4 with merged entries marked `scout-sys`; each `entailment` starts with its clause tag.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R4 lit/screening-C10.csv` shows one row per candidate; `grep RP-077 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R1, R2 and R3 are unchanged by RP-077 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results

Run 2026-12-03 (RP-077 implement):

- Candidates: 3 of 3 screened (SC-001); 0 dropped; 0 moved to contrary; 0 duplicates (Carlini et al., removed in
  revision 2, not re-added).
- Counted (unchanged): 3 links (1 direct, Tran et al.); 1 contrary.
- Newly merged links, awaiting re-review: 3, each entailment tagged with its clause: ACL 2025 agent-memory extraction
  doi:10.18653/v1/2025.acl-long.1227 ("store exposed", direct), CHI 2026 platform walkthrough doi:10.1145/3772318.3791054
  ("default retention", direct), Wang et al. arXiv 2610.41045 ("content", indirect; identity, cache and sha256 identical
  to its C10-R2 entry).
- SC-002 met: the ACL 2025 study bears on what happens to a retained LLM-interaction store (extraction), with the
  transfer limit (query access to an agent reusing its memory) stated.
- Steps 1-6 pass: sha256 equal; `music_domain` false and revision 3 on every merged entry; note 4 sentences, revision 4,
  concessions stated (no evaluated opt-in local store; memory-attack transfer limit; retention does not limit what users
  send); 3 screening rows and 3 log lines tagged RP-077; CSV 7 columns; claim-level fields and every `revised_text`
  unchanged.
- Corrections: locator pages for both published works; the CHI walkthrough's sixth platform is Pi.
- Status: implemented, awaiting re-review.

## Results (round-3 review fixes, 2026-12-03)

- Applied lit/review-round3-C10.json to C10-R4. `revised_text` now carries the store-exposure clause from
  claim_wording.r4_revised_text (lead-approved exception to FR-014), logged in the claim's `wording_log` with the
  previous text.
- Wang et al. (arXiv 2610.41045): partial, illustrative, `counted` false for R4 (topic-selected synthetic sample);
  identity fields unchanged and still counted under C10-R2. CHI 2026 walkthrough: partial, context only, `counted`
  false.
- ACL 2025 agent memory: "generally grew" (Table 2 not monotonic); stored queries are benchmark task queries.
- Mireshghallah et al. and Zhang et al. relabelled direct with lead_fix "directness per C10 rule (lead, round 3)".
- Status per the review: 4 countable links (Mireshghallah, Zhang, Tran, ACL), all 4 direct after the relabels; note
  4 sentences, `argument_note_revision` 5, CHI cited only as context outside the evidence chain; 1 log line tagged
  RP-077 (round 3).

## Results (red team RP-147, 2026-12-03)

- Verdict narrow accepted. `revised_text` now covers general-purpose chatbot transcripts (public or fictional names
  caveat; self-reports vary), default-off retention steered by defaults (Grassl et al.), no effect on provider-side
  retention, and unmeasured MidiGenesis composition transcripts (wording_log entry).
- Merged as contrary after own verification, `merged_from` "redteam-RP-147", awaiting re-review: Grassl et al. JDSR
  2021 (Crossref; 93.8% agree, 4.0% changed; indirect) and Grosse and Ebert 2025 (DataCite; about half report not
  sharing or editing; 76.5% unsure about training opt-out; direct). Brandimarte et al. 2013 (Crossref identity
  checked) recorded as a lead, not merged: no open-access copy.
- Must answer: transcript keeping is an off-by-default settings checkbox, not a consent prompt
  (src/gui/transcript_controls.cpp); uptake is not measured.
- `redteam_response` RT4-01..RT4-11. Counted: 4 links, 4 direct (unchanged); note 4 sentences,
  `argument_note_revision` 6; 3 screening rows and 1 log line tagged RP-077.

## Results (round 4, review-round4-C10.json, 2026-12-03)

- Brandimarte, Acquisti and Loewenstein 2013 verified (Crossref; OpenAlex W2143953012; author-hosted copy from
  cmu.edu cached as docs/pdf/brandimarte2013-control-paradox.pdf, sha256 2b0a0adf..., equal to the reviewer's copy;
  Abstract, Study 1 and Study 3 read) and merged as an indirect C10-R4 contrary entry, awaiting re-review; RT4-06
  reworked (c); screening row added.
- revised_text: "defaults steered such choices (Grassl et al.: odds ... about doubled in one experiment, no default
  effect in the other)" (wording_log); RT4-01 recoded b. Grassl locator adds Sec 3.2.1 p. 20 (OR 0.47).
- Mireshghallah et al. and Zhang et al. settled indirect to match their counting reviewers; count unchanged: 4
  countable, 2 direct (Tran et al., ACL 2025 memory study).
- argument_note rev 7, 4 sentences, control-paradox concession added; 1 log line and 1 screening row tagged RP-077.
- Round 5 (review-round5-C10.json): Brandimarte reviewed (contrary, accurate, indirect), pending marker dropped
  (argument_note rev 8); Grassl locator pp. 12-14 and 19-20; RT4-02 recoded b; counts unchanged 4 countable, 2 direct.
