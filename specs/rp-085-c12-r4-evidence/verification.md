# Verification trace: RP-085 (C12-R4)

Date 2026-12-03, after RP-084's edit. Backups before the edit: scratch `sk-c12/backup-rp085/` (C12.json sha256
c2f98f740f..., screening b01a205277..., search log 5cd5b78b27...). Existing C12-R4 keys: doi:10.1609/aimag.v17i3.1232,
aaai:AAAI88-009, doi:10.52202/085713-4082, doi:10.52202/085713-0793, arxiv:2308.03688 (links);
doi:10.1609/aimag.v17i3.1232 (contrary). No candidate was a duplicate.

Text extracted with `pdftotext`; sha256 of each `docs/pdf/` file recomputed and equal to `cache_sha256` (4/4).
Identity via OpenAlex (bearer header) and Crossref, logged with notes `RP-085 verify`.

| Work key | Identity | Cache file | sha256 | Locator read | Decision | Destination | Note |
|---|---|---|---|---|---|---|---|
| arxiv:2606.09863 | OpenAlex W7164201941, arXiv v1, single author | arxiv-2606.09863.pdf | match | Abstract; Sec 1 Prevalence | include, direct | links + contrary | Setting: tau2-bench (customer service) and AppWorld. Abstract says 45-48%, Sec 1 says 44-52%; both recorded. Contrary: 3% false success where state was verified, detectors AUROC 0.83-0.95 |
| doi:10.1007/978-3-032-37682-4_29 | Crossref (LNCS book chapter, ECML PKDD 2026 ADS track, 3 authors) + OpenAlex W7220474426 (lists arXiv 2603.03116) | arxiv-2603.03116.pdf | match | Abstract; Sec 1 contributions; Sec 5 corrupt-success text | include, direct | links | arXiv v1 read under its earlier title "Beyond Task Completion: Revealing Corrupt Success in LLM Agents through Procedure-Aware Evaluation"; both titles recorded |
| arxiv:2610.25768 | OpenAlex W7223026404, 7 authors match | arxiv-2610.25768.pdf | match | Abstract; Fig. 1 | include, direct | links | PDF is v2. Setting: seven reasoners, five multiple-choice benchmarks; supports partial quality, not reporting |
| arxiv:2609.38699 | Reused from `specs/rp-082-c12-r1-evidence/verification.md` (OpenAlex W7216595965) | arxiv-2609.38699.pdf | match | Abstract; Sec 1 (re-read for R4) | include, direct | links | Supports R4: strict stops leave unusable unfinished prefixes; the authors ask budget curves to state cap, realized cost, eligible candidates, stopping rule and selector. Remains a contrary entry in C12-R1 |

Transfer limit recorded in `limitations` of both false-success studies: they measure agent self-reports and benchmark
grading, not a caller-side stop-reason field. All merged items: `music_domain: false`, `review_status: "awaiting
re-review"`, scout finding kept in `scout_finding`.

Argument note rewritten (revision 4, 4 sentences, Dean and Boddy as background only); concedes contract algorithms and
that a stop reason exposes truncation but not a false completion claim (state verification did that).

Counts: **counted 4 (2 direct), labels unchanged; merged 4 links (4 direct) and 1 contrary entry, awaiting
re-review; 0 dropped.**

Checklist `checklists/evidence.md` (0/20) stays open for the independent reviewer; implementation proceeded.

**Status: implemented, awaiting re-review.**
