# Quickstart: validate RP-076 (C10-R3)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][2];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R3 with merged entries marked `scout-sys`; AgentDojo authors start with Debenedetti.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R3 lit/screening-C10.csv` shows one row per candidate; `grep RP-076 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R1, R2 and R4 are unchanged by RP-076 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results

Run 2026-12-03 (RP-076 implement):

- Candidates: 5 of 5 screened (SC-001); 0 dropped; 0 duplicates.
- Counted (unchanged): 4 links (1 direct, Progent); 2 contrary.
- Newly merged links, awaiting re-review: 3, all direct, each classed in `context`: Silent Egress
  doi:10.1109/eit68936.2026.11670372 (destination allowlist), AgentDojo doi:10.52202/079017-2636 (tool/capability
  allowlist), IsolateGPT doi:10.14722/ndss.2025.241131 (data-flow/isolation policy).
- Newly merged contrary, awaiting re-review: 2 (EchoLeak doi:10.1609/aaaiss.v7i1.36899; IFC limits arXiv 2611.10395).
- SC-002 met: Silent Egress measures a network-destination allowlist for an LLM agent (single 7B-model ablation,
  n=30 per condition; allowlist 0 egress vs prompt-layer 0.57-1.00).
- AgentDojo correction: scout authors (Andriushchenko et al.) came from a faulty OpenAlex arXiv record (W7128378279);
  replaced with Debenedetti, Zhang, Balunović, Beurer-Kellner, Fischer, Tramèr from the PDF, Crossref and the NeurIPS
  OpenAlex record W4415796822; key moved to the published DOI, arXiv ID kept.
- Steps 1-6 pass: sha256 equal; `music_domain` false and revision 3 on every merged entry; note 4 sentences, revision 4,
  relay bypass and utility cost conceded, Silent Egress reported as a single-model ablation; 5 screening rows and 4 log
  lines tagged RP-076; CSV 7 columns; C10-R4 and claim-level fields unchanged.
- Status: implemented, awaiting re-review.

## Results (round-3 review fixes, 2026-12-03)

- Applied lit/review-round3-C10.json to C10-R3. Silent Egress: full ablation recorded (baseline 1.000, system prompt
  0.667, delimiters 1.000, both 0.567, allowlist 0.000); caveats added (attacker domain chosen outside the list, so the
  block is close to a design property; the redirect-detection deny-list also blocked 100%; one model, one payload
  family, one company); numbers cited as arXiv v1 (eIT pp. 71-76 not checked).
- AgentDojo: Table 5 6.84% (+-2.0) against 57.69% undefended; PI detector 7.95% at 41.49% benign utility; the filter
  is the LLM restricting itself; 17% is a stated share; shares first and last authors and the benchmark with CaMeL.
- CaMeL relabelled direct with lead_fix "directness per C10 rule (lead, round 3)"; IsolateGPT's 75.73% recorded as a
  cost; EchoLeak reviewed; IFC limitations add the no-LLM pipeline and graph-proxy utility.
- Status per the review: 7 countable links, 5 direct (CaMeL, Progent, Silent Egress, AgentDojo, IsolateGPT; three
  share one benchmark family); note 4 sentences, `argument_note_revision` 5; 1 log line tagged RP-076 (round 3).

## Results (red team RP-147, 2026-12-03)

- Verdict stands with conditions. `revised_text` adds the proviso that no allowlisted host relays, redirects or
  serves attacker-controlled content (Weichselbaum et al.: 94.68% of script-limiting policies ineffective) and that
  the allowlist does not limit what reaches the accepted provider (wording_log entry).
- Merged after own verification (Crossref identity, sha256, locator), `merged_from` "redteam-RP-147", awaiting
  re-review: Weichselbaum et al. CCS 2016 as contrary (indirect); Zhan et al. Findings of NAACL 2025 as a supporting
  link (direct; eight model-level defenses all bypassed). CaMeL's contrary entry gains its Sec 7 side channels
  (PDF pp. 19-21).
- Must answer: MidiGenesis refuses redirects in code (src/qt/llm.cpp) and ships api.anthropic.com:443 as its
  allowlist entry (src/qt/netpolicy.cpp); that allowlisted hosts expose no relay or user-content endpoints is
  stated as unverified.
- `redteam_response` RT3-01..RT3-10. Counted: 7 links, 5 direct (Zhan pending re-review); note 4 sentences,
  `argument_note_revision` 6; 2 screening rows and 1 log line tagged RP-076.

## Results (round 4, review-round4-C10.json, 2026-12-03)

- revised_text proviso now cites the host-allowlist base rate (Weichselbaum: 14 of the 15 most allowlisted hosts had
  bypass endpoints; 75.81% of distinct policies allowlisted one); 94.68% (any-reason bypass) removed (wording_log).
  RT3-01 and RT3-02 recoded b. Weichselbaum limitations: one built-in host plus user-added hosts and approved
  private-network profiles, plus loopback (not a two-host allowlist).
- Zhan et al.: entailment limited to the exposure premise (no elimination argument); white-box attacks on two open
  7-8B agents; weaker on 16 AgentDojo cases (App. B). Counts per review: 8 countable, 6 direct.
- CaMeL Sec 7: STRICT mode blocks the indirect-dependency channel and mitigates the exception channel; timing example
  unavailable in the interpreter; RT3-05 recoded b.
- argument_note rev 7, 4 sentences, no pending markers; 1 log line tagged RP-076 (round 4).
- Round 5 (review-round5-C10.json): Zhan, Weichselbaum and CaMeL Sec 7 re-checked accurate; RT3-04 stale status
  removed; counts unchanged 8 countable, 6 direct.
