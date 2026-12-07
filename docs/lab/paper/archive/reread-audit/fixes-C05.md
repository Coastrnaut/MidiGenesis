# RP-176 fixes for C05

Source audit: docs/lab/paper/archive/reread-audit/reread-C05.json. lit/C05.json was byte-identical to the pin 541a5aa6 before the
fixes, so every link-record fix below was applied as written.

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|---|---|---|---|---|
| 1 | C05-R1 | arxiv:2302.04761 | identity (version) | applied | version now "preprint (arXiv v1, 9 Feb 2023, read); published at NeurIPS 2023 per OpenAlex, version of record not read"; cached PDF first page reads arXiv:2302.04761v1 [cs.CL] 9 Feb 2023 |
| 2 | C05-R2 | arxiv:2510.12487 | entailment | applied | entailment rewritten as context only for revised C05-R2 (no whole-file baseline, no task resolution, no visible-failure measure); counted status and review files untouched; see round-14 list |
| 3 | C05-R3 | arxiv:2304.05128 | identity (version) | applied | version now "preprint (arXiv v2, 5 Oct 2023, read); published at ICLR 2024 per OpenAlex, version of record not read"; cached PDF first page reads arXiv:2304.05128v2 [cs.CL] 5 Oct 2023 |
| 4 | C05-R3 | doi:10.31224/7995 | manuscript (line 1129) | applied (to lead list) | manuscript field; not edited here |
| 5 | C05-R3 | doi:10.31224/7995 | reference (line 771) | applied (to lead list) | reference-entry field; not edited here |

music_domain (brief rule 5): 10 links had no music_domain and the audit said nothing; all are non-music works and were
set to false, logged once per link: C05-R1 arxiv:2210.03629, arxiv:2305.11738, arxiv:2302.04761; C05-R2
arxiv:2405.15793, arxiv:2310.06770; C05-R3 arxiv:2405.15793, arxiv:2304.05128, doi:10.1162/tacl_a_00713; C05-R4
arxiv:2503.13657, arxiv:2505.00212. The other 10 links already had a boolean. Every
C05 link now ends with an explicit boolean music_domain.

## Needs round-14 review
- C05-R2 arxiv:2510.12487 (Diff-XYZ), audit defect 1, fix_kind uncount_via_review: the counted clause 'can be applied
  mechanically' is absent from the revised C05-R2 text, and Diff-XYZ supports neither 'fail visibly' nor 'resolved
  more tasks than whole-file rewrites'. Review should uncount it from C05-R2 (keep as context) or restore an explicitly
  worded premise in C05-R2 that it supports. The record entailment already says so; no counted status was changed.

## Manuscript fixes for the lead
- line 1129: current 'M6(GPT)3, MusicAgent, StruSpec and Okuda and Jo use hosted models.' -> fix 'M6(GPT)3,
  MusicAgent and Okuda and Jo use hosted models, and StruSpec names four frontier model profiles (DeepSeek V4 Pro,
  GLM-5.2, GPT-5.6-terra and Claude Sonnet 4.6) without describing a local deployment.' (doi:10.31224/7995; audit
  defect 1, also its manuscript[] verdict minor)
- line 771: current '- Ding (2026). Executable but Wrong: ...' -> fix '- Zhengyang Ding (2026). Executable but Wrong:
  Verifier-Grounded Contracts and Counterexamples for LLM-Generated Music Programs (StruSpec). engrXiv preprint, August
  2026, not peer reviewed. doi:10.31224/7995. **Preprint.**' (doi:10.31224/7995; audit defect 2, author given name
  missing)
- No action: manuscript[] verdicts false_match (author-name hits in unrelated reference entries, empty fix) at lines
  782 (arxiv:2405.15793), 827 and 838 (arxiv:2304.05128) and 817 (arxiv:2505.00212).
