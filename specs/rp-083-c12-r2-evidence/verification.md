# Verification trace: RP-083 (C12-R2)

Date 2026-12-03, after RP-082's edit. Backups before the edit: scratch `sk-c12/backup-rp083/` (C12.json sha256
a63ee14e..., screening 9f7beb1e..., search log 9166f212...). Existing C12-R2 keys: arxiv:2401.00588,
openalex:W2111087562, arxiv:2411.15997 (links); arxiv:2401.00588, arxiv:2411.15997 (contrary). No candidate was a
duplicate.

Text extracted with `pdftotext`; sha256 of each `docs/pdf/` file recomputed and equal to `cache_sha256` (3/3).
Identity via OpenAlex (bearer header), logged with notes `RP-083 verify`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| arxiv:2609.18112 | OpenAlex W7213496086, arXiv v1, 6 authors (UC Berkeley) | arxiv-2609.18112.pdf | match | Abstract; Sec 1, Table 1 | include, direct | links | Setting: implemented on SGLang. Correction: the 28-32x (VTC, DLPM) in Table 1 is relative to FairInference, not to isolation |
| arxiv:2611.23558 | OpenAlex W7236691069, arXiv v1, 8 authors | arxiv-2611.23558.pdf | match | Abstract; Sec 1; Sec 4.1 Takeaway 1; Sec 4.3 Takeaway 3 | include, direct | links + contrary | "Heavier agents slow others" in Sec 1 is motivation; the measured version is Takeaway 1. Contrary: admission gates shift unfairness to waiting (Takeaway 3) |
| arxiv:2603.00356 | OpenAlex W7133360387, arXiv v1, single author | arxiv-2603.00356.pdf | match | Abstract; Sec 1; Sec 5.2, Figs. 2-3 | include, direct | links + contrary | Setting: Kubernetes cluster with vLLM. "Rate limits ignore cost differences" is motivation (Sec 1), not measured. Contrary: 47% of spot requests throttled |

All merged items: `music_domain: false`, `review_status: "awaiting re-review"`, scout finding kept in
`scout_finding`. The study-setting rule (spec FR-011) was applied to every finding.

`no_direct_search`: not added. Three merged links are direct under the LLM-application definition (pending
re-review).

Argument note rewritten (revision 4, 4 sentences). The note states that these studies measure latency rather than
spend, and it concedes benign-user throttling, waiting shifts and throttling of lower-priority traffic.

Counts: **counted 2 (0 direct); merged 3 links (3 direct) and 2 contrary entries, awaiting re-review.** C12-R2
reaches the 3-link acceptance only after the lead's re-review counts at least one merged link (FairServe also stays
uncounted until re-reviewed).

Checklist `checklists/evidence.md` (0/20) stays open for the independent reviewer; implementation proceeded.

**Status: implemented, awaiting re-review.**
