# RP-647: rerun of the logged literature searches

Run on 2026-12-22, 12:00 to 12:40 EST. Input: `docs/lab/paper/search-log.jsonl`, lines 1-1398 (logged 2026-12-02 to
2026-12-09). One row per log line is in [rp647-search-rerun.tsv](rp647-search-rerun.tsv).

**Result: partly done.** 826 of 1398 lines were rerun. Counts mostly rose or stayed the same; the largest fall was 7%.
The Crossref and DataCite rises come from records added after the log date. The OpenAlex rise (median 13%) was not tested
by date. 202 OpenAlex lines are still open, so the item's acceptance ("rerun of all queries") is not met yet.

## Method

- A plain Python script sent each logged query again to the same public service, one request at a time per service, with
  a generic client name and no key. It saved every answer and could resume.
- The log is mostly prose, so each line was translated into a request by fixed rules plus a short list of hand-made
  exceptions. Identical requests were sent once and shared between lines.
- For every Crossref, arXiv, DataCite and Europe PMC total that had changed, the same query was sent again, limited to
  records that entered the service after the log date (TSV column `new_since`).
- Fifteen Crossref lines named no search field. The bibliographic field gave lower totals than logged; the general
  `query` field matched the usual growth, so that field was used. Line 1030 was sent as its note describes it (without
  the word "composition") and then gave exactly the logged 57.

## What was rerun

| Kind of line | Lines | Outcome |
|---|---:|---|
| Search with a logged total | 308 | drift computed, see below |
| Search where the log holds only the page size | 44 | no drift can be computed; today's total is in the note |
| Search where the log counts matching works, not hits | 7 | no drift can be computed |
| Search whose logged request had failed | 8 | first count recorded |
| Lookup by DOI, arXiv id or OpenAlex id | 459 | 820 of 822 ids still resolve |

The two ids that do not resolve did not resolve at Crossref in the log either (lines 794 and 852).

| Not rerun, reason | Lines |
|---|---:|
| Not a registry query (file reading, decision, note) | 216 |
| OpenAlex: free keyless daily budget used up; more needs a key | 202 |
| Web search tool: no free public API and no logged total | 48 |
| PDF, page or full-text download, not a search | 41 |
| Exact queries or ids not written in the log line | 29 |
| The original OpenAlex request had failed, so there is no count to compare | 29 |
| dblp answers automated requests with a bot check; not bypassed | 6 |
| Zenodo gave no answer (line 1327) | 1 |

Of the 202 open OpenAlex lines, 120 have a logged total above 25. They need three more days of the free budget, or a key.

## Drift, for lines with a logged total

| Service | Lines | Higher / same / lower | Median change (lowest to highest) | Explained by records added after the log date? |
|---|---:|---|---|---|
| Crossref | 100 | 100 / 0 / 0 | +0.5% (+0.2% to +2.3%) | Yes, all 100: new records are 97% or more of the rise |
| OpenAlex | 90 | 87 / 3 / 0 | +13% (0% to +36%) | Not tested by date (budget); see below |
| arXiv | 69 | 8 / 58 / 3 | 0% | 5 of 8 rises, exactly |
| DataCite | 29 | 5 / 24 / 0 | 0% | Yes, all 5 (94% or more) |
| Europe PMC | 20 | 9 / 10 / 1 | +1% (-7% to +9%) | 3 of 9 fully, 6 partly (33% to 74%) |

Percentages use lines with a logged count of 20 or more.

- **OpenAlex.** The log itself shows fast growth: 36 queries (lines 689-724) were counted on both 2026-12-03 and
  2026-12-04 and rose by a median of 1.4% in that one day. A 13% rise in 19 days fits that, but the cause was not
  tested record by record.
- **arXiv, not explained by date.** Lines 205 (0 to 28), 990 (8 to 9) and 991 (2 to 8) rose although no matching paper
  was submitted after the log date. The likely cause is how the query was written or read, not new work. Line 205 matters
  most: its logged "0 hits" does not repeat, and the unquoted words "rejection sampling" match loosely.
- **Europe PMC.** The rest of the rise is probably older records indexed or updated later (not checked). Line 583 fell
  from 853 to 796.
- **Small falls.** arXiv lines 94, 1104 and 1303 fell by one each; the cause was not checked.
- **Page-size lines that differ.** Line 498 ("ControlScope", Crossref) returned 5 works and now returns none. Lines 3 and
  138 returned 24 and now 22; line 158 returned 6 and now 7.

## Untested leads

The rerun first pages held 1760 works whose title and id are in none of our registers or screening tables. Most are
off topic (Crossref matches any single word). A retitled version of a work we already hold can still appear in that count.
The 30 below look most relevant, **judged by title only**. Nothing was opened, screened or checked for quality. Log lines
are in brackets.

- **C01:** The Silent Hyperparameter: Quantifying the Impact of Inference Backends on LLM Reproducibility [18]; Retrieval Augmented Generation of Symbolic Music with LLMs [35]; PlanCompiler: A Deterministic Compilation Architecture for Structured Multi-Step LLM Pipelines [128]
- **C02:** Compression meets Sampling: LZ78-SPA for Efficient Symbolic Music Generation [203]; Emotion-driven Piano Music Generation via Two-stage Disentanglement and Functional Representation [160]; The Beauty of Repetition in Machine Composition Scenarios [164]; Composing Structured Music Generation Processes with Creative Agents [164]
- **C03:** CSL-L2M: Controllable Song-Level Lyric-to-Melody Generation Based on Conditional Transformer with Fine-Grained Lyric and Musical Controls [294]; On Modelling Harmony with Constraint Programming for Algorithmic Composition Including a Model of Schoenberg’s Theory of Harmony [271]; Knowing but Not Doing: Discourse-level Constraints Adherence of Large Language Models [237]
- **C04:** Coordination Reliability in LLM Multi-Agent Systems: Progress, Failure Detection, Recovery, and Termination [331]; CausalFlow: Causal Attribution and Counterfactual Repair for LLM Agent Failures [325, 389]
- **C05:** To Add Is Machine, To Delete Is Human: Measuring and Mitigating Deletion Avoidance in LLM Code Editing [397]; SymSkill: Skill Graph for Symbolic Music Understanding [391]; LLMs Are Biased Towards Output Formats! Systematically Evaluating and Mitigating Output Format Bias of LLMs [390, 776]
- **C06:** LLM Self-Correction with DeCRIM: Decompose, Critique, and Refine for Enhanced Following of Instructions with Multiple Constraints [453]; Divide-Verify-Refine: Can LLMs Self-align with Complex Instructions? [453]
- **C08:** The ‘Measure Map’: an inter-operable standard for aligning symbolic music [527]
- **C09:** C3: Finding Counting-related Crash Consistency Atomicity Bugs for Persistent Memory [682]
- **C11:** MCP-Atlas: A Large-Scale Benchmark for Tool-Use Competency with Real MCP Servers [773]
- **C13:** Metrics for evaluation of generative Artificial Intelligence models for music [940]
- **C15:** A First Benchmark and Metric for Evaluating Polyphony in Symbolic Music using Voice Independence [942]
- **C16:** Bass and Drum Grooves in R&B: Analysis and Composition [1101]
- **C17:** Quantifying Repetition in Symbolic Music using Lempel-Ziv Compression [1168]; Computational modeling of structural repetition in music [1155]; Musical Concepts in the Latent Space of Symbolic Music LLMs [1162]
- **C18:** Probe-Assisted Fine-Grained Control for Non-Differentiable Features in Symbolic Music Generation [1245]
- **C19:** Perceptual vs. automated judgments of music copyright infringement [1306, 1310]; The perception of similarity in court cases of melodic plagiarism and a review of measures of melodic similarity [1254]
- **C20:** CompRep: A Dataset For Computational Reproducibility [1322]

## Not checked

- The 202 open OpenAlex lines, and so their first pages.
- Whether a lead was on the first page when the search was logged, and was passed over then.
- Whether any claim changes. No register, ledger, manuscript or log file was edited.

## The 202 open OpenAlex lines, rerun with the key (2026-12-24, 20:15 to 20:45 EST)

All 202 lines left open for the keyless OpenAlex budget were rerun with the project's OpenAlex key, using the same
translated requests as before (`plan.py` of the first run). 231 searches answered, all with HTTP 200. A second query per
drifted line counted the works published after the log date. Call count: 363, about 0.36 USD of the 1 USD daily budget.
One row per line is in `MidiGenesis-tmp/research-r/R215/drift.tsv`. No register, ledger, manuscript or log file was edited.

| Kind of line | Lines | Outcome |
|---|---:|---|
| Search with a logged total | 126 | 125 higher, 0 the same, 1 lower |
| Search where the log holds only the page size | 75 | no drift can be computed; today's total is in the note |
| Logged title searches that the translation does not repeat (line 627) | 1 | not drift |

- **Size of the rise.** For the 117 lines with a logged total of 20 or more, the median rise is +10.9% (+5.0% to +30.8%).
  This fits the first run (+13%) and the 1.4% a day that the log itself shows for lines 689-724.
- **Cause, as far as it could be tested.** Works published after the log date explain all of the rise on 1 line, part of
  it on 116 lines (median 16%, 5% to 59%) and none of it on 8 lines; pooled over all rising lines, 15%. The rest is older
  work that OpenAlex indexed or linked later, or changes in how its search matches. That could not be tested record by
  record: the filter on the date a record entered OpenAlex (`from_created_date`) is refused with "Plan upgrade required" on
  this key. Of the 1521 first-page works, only 40 entered OpenAlex after the log date, so the first pages that were
  screened then have barely changed.
- **The one fall.** Line 651 (works citing Pillai et al. 2014 that match "music") fell from 3 to 1. That is an index
  change (records merged or citation links dropped), not new work.
- **Lines read differently from the first run.** Line 1259 logs shown counts ("3+3+8 shown"), not totals, so it is a
  page-size line. Line 627 logged 1+1+2 for three title searches; today a plain title search for "Decibel" finds 626, so
  the logged request must have been narrower. Four page-size lines (591, 604, 1105, 1316) also show page counts that differ
  from the log for the same reason: the multi-part requests cannot be rebuilt exactly from the prose.

**Acceptance.** With this part, every logged OpenAlex search that has a written query has been rerun. Still not rerun:
13 OpenAlex lines whose exact query is not in the log, and 23 whose original request had failed. These have nothing to
compare against.

**New works, title only.** 760 first-page works published after the log date are in none of our registers or screening
tables. Most are off topic. A keyword pass over the titles, then reading those titles, gave the shortlist below. **Nothing
was opened or screened.** The log lines are in brackets.

- C09 [689-697]: Promptly Crashed: Systematic Crash Consistency Testing for LLM Agents (arXiv 2612.18011); Beyond Recall
  Accuracy: Evaluating Integrity and Crash Continuity in Persistent Memory for Tool-Using Language Agents
  (10.83249/j3ar-ej62); Governed Recovery: Dependency-Validated State Restoration for Multi-Agent LLM Systems
  (10.5281/zenodo.25129913).
- C09 [659]: Generative AI in collaborative music composition: product quality, self-reported ideational behavior, and
  cultural engagement in a quasi-experimental study (10.3389/fpsyg.2026.2052895).
- C06 [474]: The Reliability of Test-Execution Feedback from LLM-Generated Tests in Code Refinement (arXiv 2612.33596);
  Constrained Collaboration: Role Specialization, Semantic Routing, and Verification Loops in Multi-Agent LLMs (W7253798928).
- C01, C05 [40, 189, 417, 425]: Programmatic Inference: Compiling Language-Model Requests into Self-Verifying Programs
  (arXiv 2612.08326).
- C04, C17 [349]: Emergence and Amplification of Motivic Recurrence in Self-Supervised Full-Length Music Generation
  (arXiv 2612.32652).
- C05 [409, 418, 424]: Hearing Notes, Missing Melodies: Why Frontier Audio Models Need Relational Pitch Geometry (arXiv
  2612.25128); Can Text-LLMs Directly Read and Write Audio? (arXiv 2612.22854); Digital Percipient Listener
  (10.14746/ism.2026.26.1); Keep the Receipts: A Justification Ledger Helps Open LLMs Approach Frontier Performance on
  Dialogue Revision (arXiv 2612.18963).
- C11 [777, 800, 802]: Canonifier: Byzantine Fault-Tolerant, Deterministic LLM Inference Across Heterogeneous GPUs (arXiv
  2612.08359); Who Answered? A Record-Level Audit of LLM Evaluation Across API Routes (10.5281/zenodo.25404039).
- C03 [315]: Tonal Parsimony in Chord-Sequence Analysis (10.5334/tismir.419).
- C02 [189]: Homogenization Without Repetition in Verifiable LLM Post-Training (arXiv 2612.34832).
- C19 [1259]: Making Co-Creativity Observable: Mapping Claims to Evidence in Evaluations of Generative AI Creativity
  Support Tools at CHI (10.1145/3856830.3876640).

Older works on the first pages of page-size lines, also in no register (whether they were on the first page in December
was not checked): Beyond Single-Use Tokens: Durable Authorization State for Replay-Resistant LLM Agent Actions (arXiv
2608.01710) [C12, 865]; Markov Constraint as Large Language Model Surrogate (10.24963/ijcai.2024/204) and Exact
Regular-Constrained Variable-Order Markov Generation via Sparse Context-State Belief Propagation (arXiv 2605.07839) [C03, 221].

**Not checked.** Whether any shortlisted work changes a claim; the titles left out by the keyword pass; whether a work is a
retitled version of one we hold.

## Screening of the new works from the OpenAlex rerun (2026-12-24, 20:45 to 21:00 EST)

No counter found. The five works flagged as possible counters were read in full from lawful open copies (arXiv PDFs,
the Frontiers open PDF, and the alphaXiv PDF that the DOI 10.83249/j3ar-ej62 resolves to); copies are in
`MidiGenesis-tmp/research-r/R224/`. **C09:** PromptCrash (arXiv 2612.18011, Sections 4.2 and 4.4) found 185
crash-consistency bugs in Claude Code and Codex file workflows, none from the built-in editors that write a temporary
file, call fsync and rename; checkpoints taken between tool calls still split logical updates. This is a limit of the
same kind as Pillai et al. (2014), not a counter: it measures ad hoc agent writes, not a transactional store, and C09
already calls recovery a design property. AtMem (10.83249/j3ar-ej62, Sections 6.3 and 8; one author, the vendor's own
system) avoided one repeat request after a kill between a committed tool call and its reply, while the destination's
own guard stopped the duplicate effect; it supports C09 and C12 as worded. The Frontiers study
(10.3389/fpsyg.2026.2052895) has no persistence content and bears on no claim. **C06:** Zhao (arXiv 2612.33596, Tables
II, V and VII) found that at most 31.5% of failures on LLM-written tests were reliable, and refinement guided by
unreliable failures broke passing code in up to 55.6% of attempts; this supports C06's condition that the check be
sound and not written by a model. **C12:** CapLease (arXiv 2608.01710, Figure 2, Proposition 1) found equivalent
re-proposals after an uncertain outcome in 39.8% of 10,152 agent trajectories; durable state bounds admission, and
exactly-once effects need an idempotent receiver. It concerns tool actions, not LLM API calls, so the sentence "no
counted source studies LLM API calls" still holds. No manuscript or technical-report sentence has to change. Optional
additions: PromptCrash beside Pillai et al. in the C09 passage, Zhao beside "is not a sound check and must not be a
revision target", CapLease and AtMem beside Birrell and Nelson (1984) in the C12 passage. The other 15 shortlisted works
were screened by abstract only: none is a counter; supports by analogy for C01 (Programmatic Inference, 2612.08326),
C03 (NgramMarkov, IJCAI 2024), C07 (justification ledger, 2612.18963), C11 (Canonifier 2612.08359; Who Answered?,
10.5281/zenodo.25404039), C09/C12 (Governed Recovery, 10.5281/zenodo.25129913) and C14 (GroupOT, 2612.34832). **Open:**
Programmatic Inference reports that local repair used fewer tokens than rejection sampling on fixed programs; whether
that bears on C06's "resampling ... is a competitive baseline" needs a full reading. One row per work is in
`R224/screen.tsv`. No register, ledger, manuscript or log file was edited.

2026-12-24, 21:20 EST (R228). Read in full arXiv 2612.08326v2 (Guttula et al., "Programmatic Inference", IBM Research,
preprint, 14 Dec 2026; copy and sha256 in MidiGenesis-tmp/research-r/R228/). For C06 it is support with a limit, not a
counter. With model-written checks held fixed on ten text benchmarks and two Granite models (3B, 8B), resampling
without feedback gained as much as located-feedback repair over no validation (Sec 5.4.2, p. 9-10; Tables 6-7, p. 20:
IF macro, 3B/8B, repair +2.3/+1.7, rejection sampling +2.1/+2.2, Best-of-N +2.7/+2.1), which backs "resampling against
the same check is a competitive baseline". The limit: repair used about 188/175 extra generated tokens per task against
319/322 and 495/631 (p. 10), so "at equal budget" holds for attempts, not tokens. The checks are not sound (7.2-11.1% of
tasks passed every program check but failed the official verifier, Table 12, p. 25), no repair-vs-resampling test is
reported, and there is no music. No manuscript sentence must change; an optional citation in Section 6 "Other
explanations" is drafted in read.md. Not yet in C06.json.
