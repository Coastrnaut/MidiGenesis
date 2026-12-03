# Quickstart: validate RP-075 (C10-R2)

From `C:/GIT/MidiGenesis/docs/lab/paper` (Python `-I`):

1. `python -I -c "import json;d=json.load(open('lit/C10.json',encoding='utf-8'));r=d['reasons'][1];print(r['id'],len(r['links']),len(r['contrary']),[(e['work_key'],e.get('merged_from')) for e in r['links']+r['contrary']])"`
   should print C10-R2 with merged entries marked `scout-sys`.
   LLM-Redactor's `cache_sha256` is the same in C10-R1 and C10-R2.
2. For each merged entry, compare `cache_sha256` with `sha256sum ../../pdf/<cache_file>`; they must be equal.
3. Count the sentences in `argument_note`: 4 or fewer; `argument_note_revision` is 4.
4. Every merged entry has `music_domain` and `revision: 3`.
5. `grep C10-R2 lit/screening-C10.csv` shows one row per candidate; `grep RP-075 lit/search-log-C10.jsonl` shows the
   lookups.
6. Reasons C10-R1, R3, R4 are unchanged by RP-075 (diff their JSON dumps against the pre-edit snapshot in the scratch
   directory).
7. Optional, lead only: `python -I tools/integrate.py` after the re-review.

## Results

Run 2026-12-03 (RP-075 implement):

- Candidates: 4 of 4 screened (SC-001); 0 dropped; 0 duplicates within C10-R2.
- Counted (unchanged): 4 links (1 direct, Ngong et al.); 3 contrary.
- Newly merged links, awaiting re-review: 3 (IMC GPT Actions study doi:10.1145/3730567.3732912, direct; Rescriber
  doi:10.1145/3706598.3713701, direct; Wang et al. arXiv 2610.41045, indirect: synthetic conversations).
- Newly merged contrary, awaiting re-review: 1 (LLM-Redactor arXiv 2604.12064, identity, cache and sha256 identical to
  its C10-R1 entry).
- SC-002 met: the "payloads exceed task needs" half rests on 2 direct methods (Ngong LLM-judged prompts, counted; IMC
  specification measurement, merged) plus Rescriber.
- Steps 1-6 pass: sha256 equal; `music_domain` false and revision 3 on every merged entry; note 4 sentences, revision 4,
  residual leakage and utility cost conceded; 4 screening rows and 3 log lines tagged RP-075; CSV 7 columns; C10-R3,
  C10-R4 and claim-level fields unchanged; `revised_text` unchanged.
- Corrections: IMC locator pages (7-8) and the 46.5% figure narrowed to the search-query data type; Rescriber's earlier
  title-stage "same lab" exclusion superseded (distinct study).
- Status: implemented, awaiting re-review.

## Results (round-3 review fixes, 2026-12-03)

- Applied lit/review-round3-C10.json to C10-R2. LLM-Redactor contrary corrected: redaction alone left 95.0% and
  redaction plus rephrasing 94.1% combined leak on implicit-identity prompts; 43.6% includes local routing. Identity,
  cache and sha256 fields stay identical to the C10-R1 entry.
- IMC GPT Actions: 46.5% recorded as collection prevalence; over-collection rests on the whole-query examples, 9.1%
  of GPTs collecting prohibited credentials and one-fifth of Actions collecting 10 or more items.
- Rescriber: finding corrected (4.1 vs 8.0 items; 84% satisfactory; own examples 1.0 replacement, 0.3 abstraction),
  verdict partial, context only, `counted` false (premise from Zhang et al., shared senior author; prepared scenarios;
  no control).
- Zhang et al. relabelled direct with lead_fix "directness per C10 rule (lead, round 3)"; Wang et al. reviewed,
  supports, indirect.
- Status per the review: 6 countable links, 3 direct (Ngong, IMC, Zhang after the relabel); note 4 sentences,
  `argument_note_revision` 5; 1 log line tagged RP-075 (round 3).

## Results (red team RP-147, 2026-12-03)

- Verdict concede accepted. `revised_text` now says minimization limits the volume and categories sent, not what can
  be inferred or reconstructed (Ganesh; Xin; Staab), qualifies Ngong's 25.2% as LLM-judged on a judge-filtered
  subset, and states the MidiGenesis plan payload content is unmeasured (wording_log entry).
- Merged as contrary after own verification (Crossref identity, sha256, locator), `merged_from` "redteam-RP-147",
  awaiting re-review: Ganesh et al. FAccT 2025 (18.75% kept, reconstructable, overlap at most 25.51%) and Xin et al.
  SaTML 2026 (74% recoverable after commercial PII removal). Xin is labelled indirect by the C10 rule (red team:
  direct), recorded in RT2-04.
- `redteam_response` RT2-01..RT2-10 answers every audit item, the verdict and must_answer.
- Counted: 6 links, 3 direct (unchanged); note 4 sentences, `argument_note_revision` 6; 2 screening rows and 1 log
  line tagged RP-075.

## Results (round 4, review-round4-C10.json, 2026-12-03)

- Ganesh et al. corrected: individualized per-record removal, reconstruction by imputation from correlations and
  dataset statistics in a breach model (Sec 5.1, Fig. 4 added to the locator); "may pose" different risks; bearing no
  longer claims whole-feature omission failed. RT2-02 reworked and recoded b.
- Xin et al.: indirect because the mechanism is dataset sanitization before release (tested on WildChat with
  LLM-based sanitizers); 45-74% across datasets versus 20-35% auxiliary-only (p. 16).
- Zhang et al. settled indirect in C10-R2 to match the counting reviewer (qualitative content analysis; tests no
  minimization mechanism). Count unchanged: 6 countable, 2 direct (Ngong, IMC).
- argument_note rev 7, 4 sentences, no pending markers; 1 log line tagged RP-075 (round 4).
- Round 5 (review-round5-C10.json): Xin page corrected to PDF p. 11 and 'non-DP' added; Ganesh finding states risk fell
  but not in proportion (Fig. 3(c) pp. 6-7); argument_note rev 8 names the tool-result track-name path (song.summary,
  song.notes; reported to engineering); counts unchanged 6 countable, 2 direct.
