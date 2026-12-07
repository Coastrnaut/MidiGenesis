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

## Round 3 (review-round3-C12, lead decisions of 2026-12-03)

Verdicts: False Success, Truncated Reasoning and Budget Boundary Effects are supports and counted (direct). Illusion of
Success is partial and not counted (policy violations in completed tasks, not termination). The merged contrary entry
is accepted. Fixes in `lit/C12.json` (backup `sk-c12/backup-r3/`):

| Item | Fix |
|---|---|
| False Success | venue: ICML 2026 FAGEN workshop (own read, p. 1 footnote); entailment limited to "misreported termination is common", with the transfer limit (false successes end normally and would carry a "completed" stop reason) |
| False Success contrary | 3% is one dual-control domain; the author's caveat that more environments are needed to isolate causality (own read, p. 1) |
| Illusion of Success | partial; 27-78% removed from the note |
| Truncated Reasoning | entailment: partial quality only, not stop-reason reporting |
| Budget Boundary Effects (R4 link) | unusable prefix worded as the declared completed-only rule (eligibility by finish_reason=stop, Sec 2); "the authors recommend"; targets evaluation curves |
| C12-R4 `revised_text` | reviewer's optional wording adopted ("unrecognised or misreported termination"), logged in `wording_log` |
| Argument note | revision 5: 44-52% and 75.8% separate; transfer limit in the entailment; no "pending re-review" |

Counts after review: **counted 7 (5 direct)**.

**Status: round-3 fixes applied.**

## Red team RP-149 (2026-12-03)

Input: `docs/lab/paper/evidence/literature/redteam-C12.json`, C12-R4 verdict **concede**.

| Work | Role | Identity | sha256 | Locator read |
|---|---|---|---|---|
| arxiv:2608.23623 ECT | contrary (direct) | OpenAlex W7204230136 | match | Abstract; results 252/288 vs 0/288; 40/66 vs 0/66 |
| doi:10.18653/v1/2024.trustnlp-1.13 Groot and Valdenegro-Toro | contrary (indirect) | Crossref + OpenAlex W4401042415 | match | Sec 4.1.1-4.1.2; NCE definition |
| arxiv:2502.11028 Chhikara | contrary (indirect) | OpenAlex W4407690020 | match | Sec 5: GPT-4o 35%, ECE 0.45 on SimpleQA |

Correction found in verification: the red team's Groot locator ("NCE positive for all models") is the sentiment result,
and a positive NCE means underconfidence (paper's own definition); the overconfidence evidence is the math word problems
task (all models except GPT-4, Fig. 5). Recorded as `lead_fix`; the work stays contrary (self-report miscalibrated).

Findings answered (full text in `redteam_response` on C12-R4): conceded; proposed wording adopted; False Success contrary
bearing made explicit; contrary list 2 -> 5 against 9 links; Zilberstein and Dean and Boddy directness notes; base rate
accepted; must_answer: no check compares a normally ended reply with the requested sections or length
(`llm_song_plan.cpp` marks only max_tokens/pause/context stops incomplete; structural checks plus person approval), added to `gaps`.

Counts: counted links unchanged until re-review. Note revision 6, 4 sentences.

## Round 4 (review-round4-C12, 2026-12-03)

- ECT (arxiv:2608.23623): finding states the designed fault grid; completion, self-check, heuristic and critic core each
  252/288, full-trace critic 56/288, evidence-carrying 0/288; moved in the note from "the commonest incompleteness ends
  normally" to "normal stop signals cannot see such faults"; status accepted as contrary after corrections.
- Groot and Valdenegro-Toro: note now says overconfident on math word problems for all models but GPT-4, underconfident
  on sentiment; reviewer agreed the red-team locator was inverted; status accepted as contrary.
- Chhikara (arxiv:2502.11028): locator Sec 4.1 "Quantifying Baseline Calibration of LLMs", Table 2; TriviaQA GPT-4o 90%,
  ECE about 0.07 added; corrected search-log line appended (earlier line said Sec 5).
- gaps: whether people notice or act on a reported stop reason is untested (no human study); wording_log entry;
  new redteam_response item answering the red-team remark.
- answer_type on all 10 R4 redteam_response items (c,c,c,c,b,c,c,c,c,c); `no_direct_search` added; "awaiting
  re-review" removed from the note (revision 7).

Counts (reviewer simulation of integrate.py): C12-R4 counted 7, direct 5; no counted link changed this round.

## Round 5 (review-round5-C12, 2026-12-03)

- `no_direct_search`: reviewer text (9 preregistered R4 queries, 168 screened per redteam-C12.json base_rate,
  search-log-redteam-C12.jsonl; alert-fatigue and automation-bias works oppose indirectly, screened not read).
- `gaps`: names that indirect opposition; wording_log entry.
- MAST (Cemri et al.) answered item by item (c); argument_note revision 8 cites 12.4% not recognising completion and
  6.2% premature termination for "frequent".
- verdict_proposed set to partial on The Illusion of Success (doi:10.1007/978-3-032-37682-4_29).

Counts (reviewer simulation): C12-R4 counted 7, direct 5; unchanged.

## Round 6 (review-round6-C12, 2026-12-03)

- Reviewer re-verified Cemri et al. (MAST) as supports/indirect with the cited 12.4% and 6.2%; Illusion of Success
  re-recorded partial (not counted); its record already names the preprint title of the cached PDF in `venue`.
- W4 (optional, applied): C12-R4 argument_note revision 9 joins the three findings with semicolons; wording_log entry.
- Counts: C12-R4 counted 7, direct 5; unchanged.
