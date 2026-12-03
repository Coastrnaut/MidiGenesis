# Verification trace: RP-090 (C14-R1)

Date 2026-12-03. Snapshot of `lit/C14.json` before the edit: scratch `sk-c14/C14.before-rp090.json`. Existing C14-R1
keys before merge: doi:10.5281/zenodo.849964, arxiv:1611.02796, arxiv:2410.06084 (links); arxiv:2405.01480,
arxiv:2407.01502, arxiv:2410.06084, X7 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext -layout` from the `docs/pdf/` files; each sha256 recomputed and compared with the
scout's `cache_sha256` (3/3 match). Identity via OpenAlex (bearer header) and Crossref; queries logged in
`lit/search-log-C14.jsonl` with notes starting `RP-090 C14-R1`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| doi:10.1007/s10710-017-9307-y | Crossref + OpenAlex W2621854987, 4 authors match, OA green | scirea2017-metacompose-gpem.pdf | match | Sec 3.1 (p. 7, "partially conflicting" as the general MOO definition); Sec 5.2.3 (p. 14, three objectives "will generally not all be satisfied") | include, direct | links (scout-eval) | music_domain true; limitation appended: conflict asserted by design, no correlation or front measured |
| arxiv:2511.17879 | OpenAlex W4416815079, arXiv 2511.17879 | arxiv-2511.17879.pdf | match | Fig. 1 (p. 2); Sec 5 results; Tables 1-2 (p. 15): coherence-only RL loses chord diversity, GAPT improves both | include, direct | links (scout-eval) | music_domain true; counterevidence (combined reward achieves both) kept; limitation appended: shares Natasha Jaques with Jaques et al. 2017 |
| arxiv:1811.02549 | OpenAlex W2900260828 (arXiv 2018; ICLR 2020 version read) | arxiv-1811.02549.pdf | match | Fig. 1 (p. 2); Sec 3 and Table 1 (pp. 3-4): temperature trades quality for diversity | include, indirect | links (scout-eval) | music_domain false; entailment appended: set-level trade-off like Cideron et al. |

Analyze fix M1 applied: no scout text was replaced; narrowing sentences were appended to `limitations` or `entailment`.

Directness: MetaCompose and Wu et al. are proposed direct (symbolic music), so no `no_direct_search` is needed (T009
not triggered). Counted links unchanged: 2 (Freitas and Guimaraes; Jaques et al.), 0 counted direct; Cideron et al.
stays partial and uncounted.

Argument note rewritten (4 sentences): counted links carry the reason; MetaCompose, Wu et al. and Caccia et al. marked
unreviewed; Caccia and Cideron set-level only; concedes joint optima (Akhter) and method-dependent conflict (Wu's
combined reward); X7 stated as the paper's own counterevidence with numbers only (near-zero correlations, median
|rho| <= 0.22, read as neither conflict nor agreement; median 8 of 10 nondominated, expected with five objectives on a
pool of ten) (analyze fix M2).

Flagged for the lead (not edited, outside this feature's scope): `revised_text` of C14-R1 and the claim-level `gaps`
field still say the objectives "conflicted only weakly" / "conflict only weakly", which reads near-zero correlation as
weak conflict (M2), and `gaps` still lists MetaCompose as not read.

Checks: R2-R4 and all claim-level fields identical to the snapshot; old R1 links and contrary unchanged; JSON parses;
`claim-evidence-matrix.csv` unchanged.

Counts: counted 2, unchanged; merged 3 links (2 direct, 1 indirect), all awaiting re-review.

Checklist `checklists/evidence.md` (0/19 checked) stays open for the independent reviewer, per the lead's standing
decision; implementation proceeded.

**Status: implemented, awaiting re-review.**
