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
| arxiv:2504.08865 | OpenAlex W6910750859 for the arXiv DOI (corrected in round 3: my filter query missed it); title search found ISSRE 2025, doi:10.1109/issre66568.2025.00044 (W4416222629) | arxiv-2504.08865.pdf | match | Sec VI-G | include, indirect | contrary only | 19.7% of GenAI cloud incidents self-recovered, e.g. by back-off retry; provider-internal retry, not client resend |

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

## Round 3 (review-round3-C12, lead decisions of 2026-12-03)

Verdicts: Exactly-Once and Verified Tool Calls are supports and counted (direct). RetryBench and Metastable Failures
are partial and not counted. All 3 merged contrary entries are accepted. Fixes in `lit/C12.json` (backup
`sk-c12/backup-r3/`):

| Item | Fix |
|---|---|
| Li 2026 (arxiv:2611.23307) | `directness` indirect in link and contrary (no LLM in the loop), `lead_fix`; resolves T017 |
| Exactly-Once / Li 2026 | `independence_note`: same sole author, counted as two links but weighed as one source; R3 direct evidence comes from 2 independent groups (Li; Mansoor et al.) |
| Exactly-Once | 56% (in flight) and 74% (redelivery) stated separately; transfer limit (tool side effects, not LLM billing) |
| Exactly-Once contrary | keys attached in 98% of episodes; waiting works only with a short, known in-flight bound (own read, Abstract and Sec 1); bearing names keys at the callee as the real counter |
| Verified Tool Calls | limitations name Gemini Flash-Lite and the baseline's instruction to retry (own read, Sec 4.6) |
| Verified Tool Calls contrary | bearing was inverted; corrected: verify-only (no resend) about 80% success / 20% duplicates vs 72% / 28% for verify-before-retry (own read, Sec 6.3) |
| RetryBench | finding limited to GPT-5.6 Luna (10/40 vs 39/40; Sol and Terra 40/40) and to Terra and GPT-5.4 for option order; partial |
| Metastable Failures | partial: load amplification, not duplicate execution; dropped from the note |
| arxiv:2504.08865 contrary | `openalex` W6910750859; table row above corrected |
| Screening | 2 unread leads logged as `defer`: Sun (2026, Research Square) and IdempotencyBench (Gopnal Swamy 2026) |
| Argument note | revision 5: Huang dropped; "two independent LLM-agent studies"; the concession is now Exactly-Once keys and the impossibility result; double billing vs external effect; no "pending re-review" |

ICPE drop confirmed by the reviewer and the lead (T019). Identity source for round 3: none queried; the OpenAlex ID
comes from the reviewer's lookup.

Counts after review: **counted 6 (2 direct, from 2 independent groups)**.

**Status: round-3 fixes applied.**

## Red team RP-149 (2026-12-03)

Input: `docs/lab/paper/evidence/literature/redteam-C12.json`, C12-R3 verdict **narrow**.

| Work | Role | Identity | sha256 | Locator read |
|---|---|---|---|---|
| doi:10.1145/3676151.3719372 Chu et al. ICPE 2025 | contrary (reconsidered) | Crossref (4 authors); arXiv 2501.12469 v2 | match (both cached copies identical) | Sec 4 Obs. #5-#6 (MTTR OpenAI API 1.23 h, Anthropic API 0.77 h, Claude 0.93 h), MTBF paragraph (1.99 / 2.09 / 1.74 days); summary range 4-40 days conflicts with the medians (noted) |
| arxiv:2512.16959 Resilient Microservices | contrary | OpenAlex W7126208952 (ICICyTA 2025 DOI) | match | Abstract; "High duplication risk" row; T4 |

ICPE decision: the RP-084 exclusion (why test) holds for the premise; for the cost side of no-resend it is admitted as
contrary. Screening gets a new decision row; the old row stays as history.

Findings answered (full text in `redteam_response` on C12-R3): proposed wording adopted (true by construction, completion
traded for spend safety, post-execution failure rate unmeasured); tool-side-effect limit and same-author caveat in the note;
duplicate-billing prevention labelled design rationale; Exactly-Once and Verified Tool Calls direct for agents, indirect for
billing; base rate accepted; must_answer: incomplete fraction unmeasured (gaps), user-visible acknowledged retry exists
(`ai_activity.cpp`, `queue_controls_panel.cpp`), automatic retry only for rate-limit refusals (`resilience.cpp`).

Counts: counted links unchanged until re-review; contrary 7 (2 new awaiting re-review). Note revision 6, 4 sentences.

## Round 4 (review-round4-C12, 2026-12-03)

| Item | Fix (own reading) |
|---|---|
| Chu et al. ICPE | "inconsistent" removed: the 4-40 day range is the per-service mean MTBF (Table 6, 4.01-39.93 days; Anthropic API mean 5.22 d, MTTR mean 2.81 h); "delayed resend would usually succeed" labelled our inference; "median" stated; data to 2024-08-31 |
| Resilient Microservices | locator Sec V pattern-selection list; paper's own lines (avoid non-idempotent retries; unreliable external provider: jittered retries, caching, DLQ); red-team gloss removed; bearing mixed |
| Code scope | automatic retry limited to rate-limit refusals for billed remote calls; local plan-and-compose path (mainwindow.cpp:1412 -> ai.cpp requestPlan) resends after any provider error, loopback, no spend; "uncertain (a request may have been sent)" cited at queue_controls_panel.cpp:26 and agent_filters.cpp:72 |
| argument_note | revision 7; no pending markers |
| redteam_response | Chu, Resilient Microservices and must_answer answers corrected; `answer_type` on all 8 items |
| no_direct_search | added |

Counts: **counted 6, 2 direct** (direct for agent tool writes; 0 for billing). Counting check: 0 failures.

## Round 5 (review-round5-C12, 2026-12-03)

- Code re-read (read-only): `src/ai/structured.cpp:334-396` re-asks after a received but invalid structured reply
  (maxAttempts default 2, clamped 1-4; provider failures never repaired); `src/ai/ai.cpp` requestPlan resends after a
  provider error or an invalid plan; planWithFallback is called with 2 attempts (one resend), loopback only.
- argument_note revision 8 uses the reviewer's sentence; redteam_response item 7 carries the same scope.
- verdict_proposed set to partial on RetryBench (2610.15884) and Metastable Failures (OSDI'22); contrary cross-listings
  2609.29095 and 2608.02645 relabelled "contrary (concession)".
- Item 0 action no longer says "awaiting re-review"; `no_direct_search` names search-log-redteam-C12.jsonl. One
  search-log line appended.

Counts (reviewer simulation): C12-R3 counted 6, direct 2; unchanged.

## Round 6 (review-round6-C12, 2026-12-03)

- Code read at origin/main ef73eb90 (git show, read-only): src/ai/keyfile.cpp:373-392 AccountFailoverProvider::send
  resends to the next key-file account after an unusable-key failure (401/403) with a notice, at most pool size - 1
  times; usage limits are not switched (:406-418). src/workspace/retry_policy.cpp:60-63 ServerError 0/500/502/503 is
  Transient only if `retryable`; :72-76 timeout, 504, network and cut streams are Ambiguous -> AskPerson (:95); :94
  RetryNow below automaticAttempts; include/midigenesis/workspace/retry_policy.h:45 kDefaultAutomaticAttempts = 3.
  src/gui/mainwindow.cpp:1410 planWithFallback(&provider, p, 2, ...).
- C12-R3 argument_note revision 9 (W2), redteam_response[7] (W2b, :1410), gaps (W2c) replaced verbatim; wording_log
  entries. A 401/403 is a known refusal, so "shipped paths never auto-resend uncertain calls" stands.
- W5: OpenAlex W4410049399 (bearer header, HTTP 200) -> 10.1145/3676151.3719372, title matches; set as `openalex` on
  the Chu et al. contrary entry. arxiv:2512.16959 already carried W7126208952.
- Three search-log lines appended. Counts: C12-R3 counted 6, direct 2; unchanged.
