# Verification trace: RP-092 (C14-R3)

Date 2026-12-03. Snapshot of `lit/C14.json` before the edit: scratch `sk-c14/C14.before-rp092.json` (taken after
RP-091). Existing C14-R3 keys before merge: arxiv:1504.04909, doi:10.3389/frobt.2016.00040, arxiv:2310.13032,
arxiv:2606.09780 (links); doi:10.3389/frobt.2016.00040, arxiv:2606.09780 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext -layout` from the `docs/pdf/` files; each sha256 recomputed and compared with the
scout's `cache_sha256` (2/2 match). Identity via OpenAlex (bearer header) and Crossref; queries logged in
`lit/search-log-C14.jsonl` with notes starting `RP-092 C14-R3`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| doi:10.1561/2200000044 | Crossref (FnT ML) + OpenAlex W2138779671 (lists book DOI 10.1561/9781601986290, same monograph); arXiv 1207.6083 read | arxiv-1207.6083.pdf | match | Sec 1, Fig. 2 (pp. 2-3, repulsion of similar items); Sec 4.2.1 Table 4 (p. 56, DUC 2004 ROUGE) | include, indirect | links (scout-eval) | Entailment appended: limited to redundancy suppression; lr+dpp vs lr+mmr within about 0.4 ROUGE-1F |
| doi:10.1145/3321707.3321796 | Crossref + OpenAlex W2901187833 (GECCO 2019); arXiv 1811.06804 v1 read | arxiv-1811.06804.pdf | match | Abstract; Sec 2; Tables 2-3 (pp. 9-12, EA-HYP best in most image settings) | include, indirect | links (scout-eval) | Limitation appended: comparison among diversity variants, no quality-only baseline |

Independence (clarification 3): Kulesza, Taskar and Neumann, Gao, Wagner, Neumann share no author with Mouret, Clune,
Pugh, Soros or Stanley, so both merged links are independent groups (unreviewed).

Direct search (T007-T009): 9 queries, OpenAlex 6 and Crossref 3, tagged RP-092. Two hits read in full text (open
access, saved to `docs/pdf/`): Zammit et al. 2024 (arxiv-2403.07182.pdf; MAP-Elites for game text and images, not
music) and Barbaresi and Roli 2022 (barbaresi2022-wivace.pdf, Bologna repository postprint; novelty search for
melodies with preliminary illustrative results, no diversity measurement or comparison). Both excluded. The Springer
PDF link returned an HTML page and was not used. No abstract-only direct hit arose. One-line `no_direct_search` added.

Analyze fix M1 applied: no scout text replaced; narrowing appended. `music_domain` false for both (texts are not music).

Argument note rewritten (4 sentences): counted links with author overlap (at most two independent sources), the two
unreviewed independent links with limits, the logged no-direct result, Jonsson et al. not used as support; concedes the
behaviour-measure dependence and that X7 did not test this filter.

Checks: R1, R2, R4 and claim-level fields identical to the snapshot; old R3 links and contrary unchanged; JSON parses;
`claim-evidence-matrix.csv` unchanged. QDAIF's worker field still reads `direct`; the review label (indirect) wins and
the field was not edited.

Counts: counted 3 (0 direct), unchanged; merged 2 indirect links awaiting re-review; direct 0 with a no-direct closure.

Checklist `checklists/evidence.md` (0/17 checked) stays open for the independent reviewer, per the lead's standing
decision; implementation proceeded.

**Status: implemented, awaiting re-review.**
