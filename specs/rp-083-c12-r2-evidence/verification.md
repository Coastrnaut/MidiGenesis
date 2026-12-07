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

## Round 3 (review-round3-C12, lead decisions of 2026-12-03)

All 3 merged links and FairServe are confirmed as countable (supports, direct). `review_status` is set for them and for
the merged contrary entries. Fixes in `lit/C12.json` (backup `sk-c12/backup-r3/`):

| Item | Fix |
|---|---|
| FairServe (arxiv:2411.15997) | counts; "simulator" replaced by "trace-replay evaluation" in finding and context. Own read: the paper integrates FairServe in an open-source serving platform and reports a testbed of over a thousand users |
| FairServe contrary | the two duplicate entries merged into one (RPM throttles low-distribution users; 21.15x more interactions throttled; wasted tokens) |
| Token Latency Fairness | new contrary entry: VTC and DLPM left 28-32x TTFT spikes relative to FairInference (Sec 1, Table 1, read in RP-083) |
| Duru | entailment: slowdown-driven admission, not a fixed share |
| Cunningham (arxiv:2603.00356) | entailment limited to per-tenant entitlements during overload; single-author testbed limitation |
| Argument note | revision 5: TLF counterevidence conceded (shares insulate only on the dimension they enforce); latency, not spend; transfer argued, not measured; no "pending re-review" |

Counts after review: **counted 6 (4 direct)**. C12-R2 meets the 3-link acceptance.

**Status: round-3 fixes applied.**

## Red team RP-149 (2026-12-03)

Input: `docs/lab/paper/evidence/literature/redteam-C12.json`, C12-R2 verdict **narrow**.

| Work | Role | Identity | sha256 | Locator read | Setting |
|---|---|---|---|---|---|
| arxiv:2604.05164 TAB | contrary | OpenAlex W7151810064 | match | Abstract; Sec 1; Sec 5 baselines (static per-turn budgets) | benchmark evaluation (testbed) |

Also read: arxiv-2603.00356 Sec 5.2 (beside Fig. 6), 47% spot throttle rate during overload, confirmed.

Findings answered (full text in `redteam_response` on C12-R2): TAB merged as contrary; the serving-not-spend limit moved
into `revised_text` (proposed wording adopted, `wording_log`); Token Management 47% spot rejection conceded; five
LLM-serving links marked direct mechanism / indirect outcome; base rate accepted; must_answer answered from code
(`role.cpp` "call budget exhausted" before dispatch, `coordinator.cpp` remainder() and BudgetExhausted, `parallel_roles.cpp`
shared reservations) with the per-call (not per-plan) check and the missing adaptive comparison added to `gaps`.

Counts: counted links unchanged (6, 4 direct) until re-review; contrary 6 (1 new awaiting re-review). Note revision 6, 4 sentences.

## Round 4 (review-round4-C12, 2026-12-03)

| Item | Fix (own reading) |
|---|---|
| arxiv:2604.05164 TAB | savings are against static and LLM-judge baselines together; best static BFCL 27.4% at 4.3k vs TAB 28.8% at 3.4k, Tau-Bench 28.0% at 13.8k vs 29.2% at 11.3k; global per-problem cap kept, so it questions fixed splits, not caps; GRPO-trained |
| argument_note | revision 7; TAB concession reworded; no pending marker |
| redteam_response | TAB answer corrected; `answer_type` on all 8 items (c,b,c,c,c,b,c,c) |
| no_direct_search | added (direct for mechanism only) |

Counts: **counted 6, 4 direct (mechanism only; 0 direct for spend between roles)**. Counting check: 0 failures.

## Round 5 (review-round5-C12, 2026-12-03)

- Reviewer verified the round-4 TAB numbers verbatim; added that on Terminal-Bench TAB is 0.1 pp below the best static
  split ("maintained accuracy" = about equal).
- Item 0 action no longer says "awaiting re-review"; `no_direct_search` names search-log-redteam-C12.jsonl.

Counts (reviewer simulation): C12-R2 counted 6, direct 4 (mechanism only; 0 for spend between roles); unchanged.
