# Verification trace: RP-093 (C14-R4)

Date 2026-12-03. Snapshot of `lit/C14.json` before the edit: scratch `sk-c14/C14.before-rp093.json` (taken after
RP-092). Existing C14-R4 keys before merge: doi:10.1007/s11081-023-09839-3, doi:10.1136/bmj.b2393, arxiv:1403.5607
(links); contrary empty. No candidate was a duplicate.

Text extracted with `pdftotext -layout` from the `docs/pdf/` files; each sha256 recomputed and compared with the
scout's `cache_sha256` (3/3 match). Identity via OpenAlex (bearer header) and Crossref; queries logged in
`lit/search-log-C14.jsonl` with notes starting `RP-093 C14-R4`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| doi:10.2514/6.2024-4401 | Crossref (AIAA AVIATION 2024) + OpenAlex W4391949467; arXiv 2504.08721 v1 read | arxiv-2504.08721.pdf | match | Abstract; Sec III (pp. 7-8: rejection, replacement after Forrester et al., prediction); Table 4 (p. 11, relative to rejection) | include, indirect | links (scout-eval) | Multi-objective failed-evaluation link; limitation appended with the read locator |
| doi:10.1038/s43856-023-00356-z | Crossref + OpenAlex W4387407668 (Commun Med 2023, CC BY) | shadbahr2023-commmed.pdf | match | Abstract Results and Conclusions; pp. 1-2 | include, indirect | links (scout-eval) | Scout entailment already limited to "how unknown values are filled changes downstream results"; limitation appended |
| doi:10.1186/s40537-021-00516-9 | Crossref + OpenAlex W3170657538 | emmanuel2021-jbigdata.pdf | match | Deletion section (pp. 3-5) | exclude (redundant) | none | Restates complete-case bias (Sterne et al.); the pairwise-deletion point is a cited classical result that does not bear on ranking |

Direct and contrary search (T008-T010): 8 counted queries, Crossref 6 and Europe PMC 2, 3 of them aimed at the
opposite result. OpenAlex refused all 6 planned queries (daily budget exhausted; no funds added) and DBLP served a
bot-check page (not bypassed); both are logged and not counted. One supportive lead, Diop 2026 (SSRN, "Evidence-Gated
Ranking under Score Clipping and Missing Data"), was seen at abstract level only, recorded provisional and not merged.
No direct or contrary study found; one-line `no_direct_search` added; `contrary` stays empty.

Argument note rewritten (4 sentences): counted links (Le Digabel and Wild, Sterne et al., Gelbart et al. with the
method-versus-baseline caveat) plus Bussemaker et al. and Shadbahr et al. (unreviewed); states that no work ranks music
candidates, no X experiment tested unknown values, and the logged contrary search found nothing.

Analyze fix M1: no scout text replaced (only `limitations` appended).

Checks: R1-R3 and claim-level fields identical to the snapshot; old R4 links unchanged; JSON parses;
`claim-evidence-matrix.csv` unchanged.

Counts: counted 3 (0 direct), unchanged; merged 2 indirect links (1 multi-objective) awaiting re-review; 1 dropped.

Checklist `checklists/evidence.md` (0/17 checked) stays open for the independent reviewer, per the lead's standing
decision; implementation proceeded.

**Status: implemented, awaiting re-review.**
