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
