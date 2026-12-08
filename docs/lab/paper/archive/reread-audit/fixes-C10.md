# RP-176 fixes for C10

Source audit: docs/lab/paper/archive/reread-audit/reread-C10.json (24 links, 0 major, 4 minor, 0 counted changes). Pin 541a5aa6.
Record fixed: docs/lab/paper/evidence/literature/C10.json (one wording_log entry per change).

| # | reason | work_key | field | outcome (applied/adapted/obsolete/declined) | note |
|---|--------|----------|-------|---------------------------------------------|------|
| 1 | C10-R2 | arxiv:2310.07298 | entailment | applied | current == pinned; audit fix applied as written; Table 3 (PDF p.8) checked against the cached arXiv v2: anonymization lowers accuracy but "is not very effective" |
| 2 | C10-R2 | arxiv:2610.41045 | entailment | applied | current == pinned; now names the synthetic mental-health conversations, consistent with the C10-R4 entry |
| 3 | C10-R3 | doi:10.14722/ndss.2025.241131 | identity (title) | applied | current == pinned; title checked on PDF p.1 of the cached copy: "...Architecture for LLM-Based Agentic Systems" |
| 4 | C10-R3 | doi:10.1145/3605764.3623985 | manuscript (line 956) | declined (record) | manuscript-field defect; not edited here, copied below for the lead |

Additional record normalisation (brief rule 5, not audit defects): music_domain was absent on 15 links and is now an
explicit `false` (none of these works studies music; the audit read every one as false): C10-R1 doi:10.1145/3359591.3359737,
doi:10.1109/TSE.2008.88, doi:10.1007/978-3-642-55415-5_38, doi:10.18653/v1/2025.naacl-long.173; C10-R2
doi:10.1007/978-3-642-55415-5_38, arxiv:2310.07298, doi:10.1145/3613904.3642385, doi:10.18653/v1/2025.findings-acl.1343;
C10-R3 doi:10.1109/PROC.1975.9939, doi:10.1145/3605764.3623985, arxiv:2503.18813, arxiv:2504.11703; C10-R4
arxiv:2407.11438, doi:10.1145/3613904.3642385, doi:10.1609/aies.v8i3.36735. Each logged once in wording_log.

## Needs round-14 review

None (no defect has changes_counted true or fix_kind uncount_via_review).

## Manuscript fixes for the lead

- line 956: current 'Default-deny destinations block exfiltration paths that LLM-integrated applications otherwise expose, provided the allowed hosts do not relay or redirect (Greshake et al. 2023).' -> fix 'Default-deny destinations block exfiltration paths that LLM-integrated applications otherwise expose (Greshake et al. 2023), provided the allowed hosts do not relay or redirect.' (doi:10.1145/3605764.3623985; audit defect 1)
- line 817: manuscript[] verdict false_match for doi:10.18653/v1/2025.acl-long.1227 (the line is the Ouyang et al. 2025 reference entry, a different work). No fix needed; listed for completeness.
