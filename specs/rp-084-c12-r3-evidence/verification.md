# Verification trace: RP-084 (C12-R3)

Date 2026-12-03, after RP-083's edit. Backups before the edit: scratch `sk-c12/backup-rp084/` (C12.json sha256
a3e070d2..., screening baaa3fef..., search log f666671c...). Existing C12-R3 keys: doi:10.1145/2080.357392,
doi:10.1145/568522.568525, doi:10.1145/2429069.2429100, arxiv:2611.23307 (links); doi:10.1145/2429069.2429100,
arxiv:2611.23307 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext`; sha256 of each `docs/pdf/` file recomputed and equal to `cache_sha256` (6/6).
Identity via OpenAlex (bearer header), Crossref and the USENIX proceedings page, logged with notes `RP-084 verify`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| arxiv:2609.29095 | OpenAlex W7214317934, arXiv v1, single author (Jiapeng Li, Microsoft) | arxiv-2609.29095.pdf | match | Abstract; Sec 1 | include, direct | links + contrary | Setting: fault-injected MCP sandbox, 25,930 episodes, 9 models, 3 harnesses. Same single author as counted Li 2026 (arxiv:2611.23307): not independent evidence. Contrary: idempotency keys cut duplicates 28% to 4% |
| arxiv:2610.15884 | OpenAlex W7221791355, 3 authors match | arxiv-2610.15884.pdf | match | Abstract; Sec 1 | include, direct | links | PDF is v4, retitled "RetryBench: Evaluating Retry Decisions and Idempotent Recovery of LLM Agents after Tool-Call Timeouts"; OpenAlex keeps the older title. Setting: four synthetic tasks, 1,728 decisions |
| arxiv:2608.02645 | OpenAlex W7172533695, 3 authors match | arxiv-2608.02645.pdf | match | Abstract; Sec 6.2 Fig. 2; Sec 6.3 Fig. 3; Sec 6.4 | include, direct | links + contrary | Finding corrected: retry-only duplicates 32/52/76% (record_invoice) and 20/44/72% (activate_customer) at low/medium/high faults; wrapper 0-20%. Setting: simulated tools, one model, seed 42. Contrary: verify-before-retry |
| url:...osdi22/presentation/huang-lexiang | USENIX OSDI 2022 page and PDF header (Lexiang Huang et al.); not found in OpenAlex title search | usenix-osdi22-huang-metastable.pdf | match | Abstract; Sec 3, Table 1 | include, indirect | links | 22 incidents, 11 organizations; retry policy the most common sustaining effect (over half); no LLM, load amplification rather than billing |
| doi:10.1145/3676151.3719372 | Crossref + OpenAlex W4410049399 (ICPE 2025); twin arXiv 2501.12469 v2 | arxiv-2501.12469.pdf | match | Abstract; MTBF/MTTR results | exclude (scout: direct) | none | Outage frequency and recovery time do not show uncertain execution or duplicate effects: fails the why test for C12-R3. Screening row logged |
| arxiv:2504.08865 | Not matched by arXiv DOI in OpenAlex; title search found ISSRE 2025, doi:10.1109/issre66568.2025.00044 (W4416222629) | arxiv-2504.08865.pdf | match | Sec VI-G | include, indirect | contrary only | 19.7% of GenAI cloud incidents self-recovered, e.g. by back-off retry; provider-internal retry, not client resend |

All merged items: `music_domain: false`, `review_status: "awaiting re-review"`, scout finding kept in
`scout_finding` where reworded (and `scout_locator` for contrary entries).

Directness label note: C12.json lists counted link arxiv:2611.23307 (Li 2026) as `direct`, but the round-2 review
(`claim-evidence-matrix.csv`, independent-review-round2-e) labels it `indirect`; the review label wins, so counted
direct stays 0. The JSON label was not changed by this feature (counted link outside the merge scope); flagged for the
lead's re-review.

`no_direct_search`: not added. Three merged links are direct under the LLM-agent definition (pending re-review).

Argument note rewritten (revision 4, 4 sentences): caller cannot tell whether a call ran and output commit applies
(Birrell-Nelson, Elnozahy, Ramalingam-Vaswani); LLM-agent duplicate and misreport rates (pending re-review) and Li
2026; hence record before dispatch and no automatic resend without an idempotency guarantee; concessions
(idempotency keys, verify-before-retry, provider back-off retry, cost of waiting) with resend left to the user.

Counts: **counted 4 (0 direct per round-2 review); merged 4 links (3 direct, 1 indirect) and 3 contrary entries,
awaiting re-review; 1 dropped (ICPE).**

Checklist `checklists/evidence.md` (0/20) stays open for the independent reviewer; implementation proceeded.

**Status: implemented, awaiting re-review.**
