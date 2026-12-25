# RP-542: the 11 unread leads for claim C12 (budgets and cost limits)

Looked up and read on 2026-12-12 (EST). Lead list: `litlint-check.md` lines 225-239 and `litlint-links.tsv` rows "unread budget
lead". Sources were judged only on text actually read. Abstract-only sources are not evidence. Nothing here is counted: the
counts, the matrix, `C12.json`, the C12 node and the papers are unchanged. Proposed edits are in `rp542-patches.tsv`.

**Result: 5 read (4 in full, 1 main text without appendices), 4 abstract only, 2 nothing readable.**

## What could be read

| # | Source | DOI or URL | Read on 2026-12-12 | Bearing on C12 |
|---|---|---|---|---|
| 1 | Alan Demers, Srinivasan Keshav, Scott Shenker, "Analysis and Simulation of a Fair Queueing Algorithm", 1989, ACM SIGCOMM CCR 19(4), 1-12 | 10.1145/75247.75248 (same paper: 10.1145/75246.75248) | Full text, open course copy at web.stanford.edu (cs244); formulas and data tables are garbled in the scan | R2: supports the idea of isolation, qualifies fixed shares |
| 2 | Shengyao Sun, "Did It Happen? Counterfactual Evaluation of LLM Agent Recovery from Ambiguous Tool Outcomes", 2026 (posted 19 Aug) | 10.21203/rs.3.rs-10730245/v1 | Full text, publisher PDF, CC BY 4.0, preprint | R3: supports the uncertainty, qualifies no-resend; R4: supports the state check |
| 3 | Sanjana Gopnal Swamy, IdempotencyBench. Current paper: "Exactly Once Across Retries and Restarts: Measuring Duplicate and Stale Side Effects in Tool-Using LLM Agents", 2026 (12 Nov). The title in our log, "Do LLM Agents Act Exactly Once? Measuring Idempotency Violations Under Retries" (July 2026), is superseded | 10.5281/zenodo.24165778 (old: 10.5281/zenodo.24166027); github.com/gssanjana4/idempotencybench | Main text, Sections 1-9 and Limitations, plus a summary of the repository front page; appendices not read; old version: record page only. CC BY 4.0, preprint | R3: supports, with a qualification |
| 4 | Albert Schmidt, Michael Harris, "Reducing Security Alert Fatigue: A Recommender System for Prioritizing Static Analysis Warnings Based on Historical Developer Feedback", 2026 | 10.2139/ssrn.7163538 | Abstract only (Crossref); SSRN refused access (403); no other copy found | Not judged |
| 5 | Johann Laux, Hannah Ruschemeier, "Automation Bias in the AI Act: On the Legal Implications of Attempting to De-Bias Human Oversight of AI", 2025, accepted by European Journal of Risk Regulation | 10.2139/ssrn.5117560; arXiv 2502.10036 | Full text, arXiv accepted version | Irrelevant to R1-R3; background only for R4 |
| 6 | Stephen Rice, Krisstal Clayton, Jason McCarley, "The Effects of Automation Bias on Operator Compliance and Reliance", in Human Factors Issues in Combat Identification, pp. 265-276, 2017 (Crossref online date) | 10.1201/9781315587387-22 | Nothing: the publisher page shows the title only, the university page refused access (403) | Not judged |
| 7 | Lauren Kahn, Emelia S. Probasco, Ronnie Kinoshita, "AI Safety and Automation Bias: The Downside of Human-in-the-Loop", CSET issue brief, Nov 2024 | 10.51593/20230057 | Full text, publisher PDF, CC BY-NC 4.0 (endnotes not checked) | R4: qualifies |
| 8 | Shubham Soni, "Sociotechnical Challenges of Defence AI: Automation Bias, Human Control and Accountability", 2026 | 10.2139/ssrn.6559760 | Abstract only (Crossref); no open copy found | Not judged |
| 9 | Caleb Janski, "Sycophancy, Automation Bias, and Compressed Diffusion: An Unaddressed Convergence in AI Governance", 2026 | 10.2139/ssrn.6337818 | Abstract only (Crossref); no open copy found | Not judged |
| 10 | Seth Asare, "The Auditor and the Algorithm: Automation Bias in AI-Assisted Cybersecurity Control Assessment", 2026 | 10.2139/ssrn.6684598 | Abstract only (Crossref); SSRN refused access (403). The abstract describes a proposed study, with no results | Not judged |
| 11 | Francesco Branda, Massimo Ciccozzi, "Automation Bias and the Erosion of Physicians' Cognitive Sovereignty", 2026, NEJM AI 3(11), 22 Oct | 10.1056/ailtr2600987 | Nothing: publisher refused access (403); Crossref has no abstract. A different 2026 article by the same authors turned up and was not used | Not judged |

SSRN was tried directly for leads 4 and 10 only. Leads 8 and 9 were looked up through Crossref and web search.

## What the five readable sources say

**1. Demers et al. 1989 (R2).** A gateway that gives each conversation its own fair share stops a flooding sender from shutting
out the others (Sec. 4, Scenario 3); with first-come-first-served service the two well-behaved senders are almost shut out. The
evidence is a derivation for one gateway (Sec. 2.3) and packet simulations of six small networks without confidence
intervals; the authors call these tests limited and inconclusive (Sec. 5). Three limits matter for us:

- The share is of link capacity among *active* senders (Sec. 2.1-2.2), so unused share goes to others. Our shares are fixed counts.
  The paper therefore supports isolation, not fixed shares.
- The authors accept the objection that some users need more than an equal share, and answer with weights whose values are
  hard to agree on (Sec. 5). This supports our existing sentence that static shares can starve the role that needs more.
- Fair shares alone were not enough; the senders also had to limit themselves (Sec. 4, Scenario 2).

It measures bandwidth and delay, not spend. It would be another indirect link, like the six already counted.

**2. Sun 2026 (R3, R4).** Each test pairs two cases that look the same to the agent: the action never ran, or it ran and the
reply was lost. Without more information, no policy can get both right, so the score cannot pass 0.5 (Sec. 4.1). In the main test
(one model, 243 pairs per condition) advice alone scored 0.498, a status query 0.807 and a stable key 1.000 (Sec. 6.1,
Table 2). The suite is synthetic: 81 templates from three state machines (Sec. 9). Single author, preprint.

- Supports R3's premise that the caller cannot know, and that a retry is safe only with a key or a status check.
- Qualifies no-resend: never resending is right only in the case where the action ran; in the other the work is left undone
  (Sec. 4.1). R3 already says it trades completion for spend safety.
- A status query did not settle it: in one task family the model read the correct status and still stopped in 74 of 81
  cases (Sec. 6.2, Table 5).
- Supports R4: 183 of 1,213 completion claims (15.1%) contradicted the real state (Sec. 6.4, Table 7).
- Side finding: 151 of the study's 2,326 model requests got no complete response at first attempt, and its own runner retried
  them (Sec. 5.3 and 7). It does not say how many had run or been billed, so our gap "how often LLM calls fail after execution is
  unmeasured" stands.

**Error found in our log.** `screening-C12.csv` line 43 says five models "retried blindly about half the time". That wording comes
from the paper that cites Sun (arXiv 2609.29095, Sec. 1). Sun's own table shows something else: about half is the *success
score*. With advice only, the main model succeeded in 242 of 243 cases where the action had not run and in 0 of 243 where it had
(Table 4), so it retried almost every time.

**3. Gopnal Swamy 2026, IdempotencyBench (R3).** 12,733 simulated episodes, six models, four providers, plus 576 on a payment test
service. After a committed action, a bare server error led to duplicates in 42 of 64 episodes for one model; a message saying
the outcome is unknown cut that to 4 of 64 (Sec. 7.1, Table 3). Restarted with the task only, 155 of 192 sessions repeated a
finished step; with a short note about the interruption nearly all duplicates went away (Sec. 5). Single author, preprint.

- Supports R3: after an unclear failure agents often repeat actions, so recording the request and labelling it uncertain is sensible.
- Qualifies R3: the "unknown" message can also stop work that should have been done. Before a commit, another model skipped the
  action in 30 of 64 episodes against 2 of 64 under a timeout (Sec. 7.1). The author advises a completion check with it (Sec. 9).
- Limits: simulated effects; rates on the payment service fell inside the simulator's interval in only 7 of 17 cells (Sec. 8). It
  studies agents' tool actions, not a person deciding on a resend, and not LLM billing.
- Our log calls it a study of scripted agents. That is out of date: it now tests real models. The repository also corrects an
  earlier result (duplicates with keys for one model: 0.27 became 0.92), so the July figures must not be cited.

**5. Laux and Ruschemeier 2025 (R4 background).** Legal analysis of the duty to make human overseers aware of over-reliance. It reports no
experiment. It argues that awareness alone may not be enough (Sec. III.1, VI), that over-reliance in one decision is hard to prove
(Sec. IV.1) and that the causes are still uncertain (Sec. V.1-V.2). It says nothing about stop reasons or incomplete output.
The screening label "opposes" was given on the title; the text does not support it.

**7. Kahn et al. 2024 (R4).** Policy brief with three case studies (cars, airliners, missile defence). It tells of a driver who
ignored repeated alerts (Case Study 1) and of a cockpit where many simultaneous alerts made the situation hard to recognise
(Case Study 2), and concludes that a person in the loop does not prevent every error. The cases were chosen as illustrations and
come from secondary sources, so the evidence is weak and far from our setting. It does bear on one word: showing a stop reason
is not the same as someone noticing it.

## Verdict: does anything weaken or narrow C12?

1. **The claim itself: no.** Nothing read contradicts that caller-side limits bound requests and declared output. No lead tests this
   for LLM spend, so the claim stays design rationale without a direct study.
2. **R1:** none of the leads bears on it.
3. **R2: no change.** Demers et al. back isolation, and their limits are already in the wording (fixed limits waste capacity; static
   shares can starve a role).
4. **R3: no narrowing, one sharper statement of the cost.** The refusal to resend is as blind as a blind retry; it only picks the
   cheaper mistake. R3 says this in weaker words. Sun's paired cases would let us say it exactly.
5. **R4: one small narrowing proposed.** "Expose" can be read as "people will notice". `C12.json` already lists this as untested in
   `no_direct_search` and `gaps`, but the reason's own sentence does not say it. The patch adds it. This rests mainly on the absence
   of a study, with Kahn et al. as weak illustration, not as counted evidence.
6. **The sentence that alert-fatigue and automation-bias works "oppose indirectly"** rested on titles. After reading: one qualifies
   R4 weakly, one is background, four are abstract only, two could not be read. The patch says so.

Should any be counted? That is for the reviewer. Sun and Gopnal Swamy are the strongest candidates for R3 and both would be rated indirect.
Any count needs the normal independent link review first.

## Open

- Leads 4, 6, 8, 9, 10 and 11 remain unread. A library copy or the authors would be needed. Until then RP-542's condition "the
  deferred budget-claim leads read" is met for 5 of 11.
- A defence report (DTIC ADA496817) on false alarms and misses looked related to lead 6. Access was refused (403) and it was not
  confirmed to be the same work, so it is not used.
- The other half of RP-542 (log every first-search hit) was outside this task.

## Second look for the six unread leads (2026-12-24, 20:01-20:12 EST, R212)

On 2026-12-24 we looked once more for a lawful open copy of leads 4, 6, 8, 9, 10 and 11. We searched by title and DOI only, in four places: Crossref (links and licence), OpenAlex (`oa_url` and locations, no key), the arXiv API (title, and author where useful) and the authors' own pages (ORCID records, Francesco Branda's personal site, the Embry-Riddle portfolio page for lead 6) plus one general web search per title. **No copy was found, so nothing was read and nothing new is judged.**

- **Leads 4, 8, 9 and 10 (SSRN).** OpenAlex marks them "green". Its `oa_url` is only the SSRN DOI, and both the SSRN page and SSRN's PDF link refused access (403). Crossref lists no full-text link. arXiv and the web search found no copy. Shubham Soni's ORCID (lead 8) points only to SSRN. The other authors have no ORCID or ORCID-listed page.
- **Lead 6 (Rice, Clayton, McCarley, CRC chapter).** OpenAlex lists it as closed and Taylor & Francis shows only the record. The Embry-Riddle portfolio page refused access (403), and so did the DTIC report ADA496817 (403). That report is still not confirmed to be the same work. The Embry-Riddle listing gives Ashgate 2010 as the first edition (pp. 265-276), while our row uses the 2017 Crossref date.
- **Lead 11 (Branda and Ciccozzi, NEJM AI letter).** OpenAlex lists it as closed and the publisher refused access (403). Branda's ORCID and personal site have no copy. Their other 2026 article (doi:10.1016/j.ailsci.2026.100158) was again not used.

**Stated unread.** Leads 4, 6, 8, 9, 10 and 11 are still unread after two looks (2026-12-12 and 2026-12-24). Nothing they contain counts for or against C12, and the screening labels based on their titles give no bearing. No counter-evidence was found. RP-542's condition "the deferred budget-claim leads read" stays met for 5 of 11. Only a library copy or a request to the authors could change this, and we did neither.

**Limit.** The early screening logs cannot be rebuilt. The first searches that turned up these leads cannot be re-run to the same results, so we cannot show that the list of 11 leads was complete or that no other lead was dropped at that stage. RP-542's other half (log every first-search hit) can therefore be closed only for searches run from now on.

Lookup notes: `C:/GIT/MidiGenesis-tmp/research-r/R212/` (no source files saved, because none could be obtained).
