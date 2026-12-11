# REV-06 and REV-16: plan for the internal RC1 paper and the final research documents

Research lead, 2026-12-09 (EST). Plan only. Nothing here edits the manuscript, the deviation logs, the registration or
any frozen file. It answers register items REV-06 and REV-16 of [../research-review.md](../research-review.md)
(section 8, lines 437 and 447), reshaped by three owner decisions:

- The current paper becomes **"Internal RC1 exploratory research - not for submission"**. It stays internal for good.
- The final research documentation set is about 8-12 plain Markdown files in total, the paper and the assertion
  outline included.
- A later peer-reviewed paper reports a new study of about 400 run slots (the "$400 study" in this plan). It cites the
  internal paper only as design rationale, never as evidence.

Context read: `docs/lab/paper/` (manuscript, assertionoutline.md, README.md, handoff.md, v2/), the advisory review,
the REV audit files in this folder, and section 2.1 of `docs/lab/engineering/rounds/round8/round8-master-plan.md`
(RC1 closeout: "Rewrite the existing paper as Internal RC1 exploratory research").

"RC1" below means the exploratory runs on the release-candidate build: the 42 Round 6 entries, the paid supplement and
RP-031, and the other exploratory runs counted in the Round 8 run inventory. None of their results is used or
predicted here.

---

## 1. Primary question and actual contribution

### 1.1 Primary question

The registered primary question (`paper/researchquestions.md`) is comparative. It asks what advantages or
disadvantages in control, structural adherence, validity and reproducibility come from combining general-purpose LLMs,
the MGL plan language and deterministic engines, under matched tasks and resources. The internal paper does not
answer that question. No arm compares plans with direct note writing, or models with each other, at matched budget.
One registered contrast does compare roles with one-shot plans at a matched median cost: paid supplement arm C (the
role route) against arm D (k one-shot plans). It is part of RC1, is exploratory, and is held in Section 5.13. The question the internal paper can answer is narrower: what the deterministic substrate
does with plans it is given, on one machine and build, and which of its mechanisms work, fail or cannot be measured as
built. The comparative question passes, unchanged in wording, to the $400 study.

### 1.2 Actual contribution

The internal paper describes one system with a status label on every component: implemented, tested in the
repository, measured here, observed in logs, or planned. It reports an offline audit (X1-X7), a descriptive replay of
183 recorded LLM-written plans (X8), and the RC1 exploratory runs, each with its full denominator. Its most useful
results are failures: a silent genre fallback, silent integer truncation, an `energy` dead zone, same-pitch overlaps
that MIDI cannot hold, misassigned metrics, a ranking endpoint that a random ranking matches, and RC1 parts that the
build could not measure (for example E32 part 2). It also gives a literature-based design rationale for 20 claims,
audited link by link (REV-02: 392 counted links, 258 of them support their reason only in narrower wording). Finally it
gives the candidate questions and rejected designs that the $400 study chooses from. All of it is exploratory, from
one team and one Windows host, and was not reviewed by people outside the project.

### 1.3 Core narrative (five sentences, for the abstract and introduction)

1. An LLM writes a plan in a validated language; seeded engines turn the plan into MIDI; one workspace guards edits.
2. On one machine and build, the step from accepted plan to MIDI repeated exactly, and recorded plans stayed valid.
3. The audit found real defects at each stage, listed with counts, and some planned measures could not run.
4. Literature motivates each design choice, often by analogy from other fields; it is not evidence about this system.
5. Whether plans, roles, tools or models help at matched cost is not shown. One exploratory contrast, paid supplement
   arm C against arm D, is held in Section 5.13 (RC1); the $400 study is designed to test the question.

---

## 2. Section-by-section outline of the internal paper

### 2.1 Evidence labels

Every paragraph of the internal paper carries one of these labels. The label goes in the text ("Observed:", "Product
test:" and so on), not only in comments.

| Label | Meaning | Allowed verbs | Never |
|---|---|---|---|
| **Observed** | A run record or log shows it happened, with a count and a denominator | ran, produced, refused, matched, failed | "shows that the design works" |
| **Product test** | A repository test, gate or by-construction check passes; the property holds by the code's design | passes, enforces, rejects by construction | "evidence of benefit" |
| **Exploratory association** | A comparison, correlation or contrast in exploratory data, with estimate and interval | was associated with, differed by, was higher in this sample | confirms, proves, significant (without "exploratory, unadjusted" or "Holm-adjusted, exploratory"), causes, improves |
| **Literature** | Another work's finding, with locator and directness (direct or indirect) | reports, found, in [setting] | "supports MidiGenesis", "shows our design works" |
| **Post-hoc explanation** | A reason offered after seeing the result | may explain, is consistent with | "because" stated as fact |
| **Untested hypothesis** | A claim no run has tested | we expect, is untested, would be tested by | any result verb |

Words banned in the whole internal paper: "confirmatory", "demonstrates" (for a comparison), "reproducible" without
"repeatable on one machine and build", "first", unqualified "novel", "quality", "coherent", "creative", "better music".
Registered entries keep their registered names ("primary", "family") as facts about the registration, but their results
are reported as exploratory associations, as Round 8 section 2.1 requires ("Do not call exploratory p-values
confirmatory").

### 2.2 Front matter

- **Title.** "MidiGenesis RC1: an internal exploratory report on a plan-to-MIDI system". Banner on line 1:
  **Internal RC1 exploratory research - not for submission.**
- **Status box.** Internal. Not peer reviewed; all reviews were simulated, AI-assisted passes. One host (Windows).
  One team. No human participants or listening. Superseded for publication by the $400 study, which cites this report
  only as design rationale.
- **Abstract (about 200 words).** The five narrative sentences of section 1.3, the X8 replay counts, the top three
  failures, and one sentence on RC1 scope. **[RC1 SLOT A: one sentence giving RC1 attempts, completed, valid, failed
  and not-run counts from the run inventory. No outcome words chosen before the counts exist.]**

### 2.3 Section 1. Introduction

- Problem: LLMs can write music text, call tools and act as several agents. Systems differ in what the model writes.
  **Literature** (Section 2 sources).
- Primary question as registered, and the statement that this report does not answer it (section 1.1 above).
- The question it does answer, the contribution (section 1.2) and the evidence labels table.
- Pointer to "Claims not made" (section 3 of this plan becomes paper Section 9).

### 2.4 Section 2. Related work (short)

- **Literature** only. A one-table closest-work matrix along the review's axes (what the LLM writes, executor class,
  seed and environment pinning, constraint semantics, validation vs repair, persistent scoped state, independent
  evaluation, song/album scope, artifact availability), from `novelty-matrix.md` and REV-07.
- Named prior art stated plainly: an LLM song plan expanded by non-neural engines (M6(GPT)3), stale-source refusal for
  LLM score edits (SeraEdit), multi-agent composition (ComposerX), an attribute layer (MuseCoco), typed contracts
  (StruSpec). "Not found among the 16 examined" is never "not done anywhere".
- Full related work goes to the technical report.

### 2.5 Section 3. System

- **Product test** and **Observed** only. One paragraph per stage of the acceptance flow (section 5 of this plan),
  each with its status word.
- **Figure 1**: the architecture figure (section 4 of this plan).
- **Table 1**: the acceptance flow table (section 5 of this plan).
- "Not implemented" list (from manuscript 3.9), and the explicit-note escape hatches (`PATCH`, `THEME ... MOTIF`
  literal pitches), so the text never implies that the LLM never writes notes.

### 2.6 Section 4. Method

- **Observed** (chronology). For each block (X1-X7, X8, RC1 entries, paid supplement): question registered when,
  analysis code written when, any pre-run exposure, run date, post-hoc analyses. Registration was internal.
- Units: every statistic names its independent unit. Seeds, repair turns, notes and tracks are not independent
  samples.
- Build and host: the pinned build `f30c9b8d` for X1-X8; the RC1 candidate build for RC1. **[RC1 SLOT B: candidate
  SHA, toolchain, run window, operator environment as recorded per run.]**
- Deviations: a short list naming items 1-34 of `deviations.md`, with items 26-34 in full in the paper (section 7 of
  this plan).

### 2.7 Section 5. Results: offline audit and X8 replay (existing evidence)

Each experiment gets one paragraph and is split by label:

| Experiment | Observed | Product test | Exploratory association | Post-hoc explanation |
|---|---|---|---|---|
| X1 determinism | 72/72 `generate`, 60/60 `mgl compile` pairs byte-identical, one host | expected property of a seeded generator | none | none |
| X2 prose vs structured | ceiling on all preregistered constraints | none | genre: 6/24 prose vs 24/24 structured (post hoc McNemar, exploratory) | the parser's genre vocabulary; 18 prose briefs fell back to progressive_trance |
| X3 parameter control | `density` truncated to integers; `energy` inert below 0.5 | none | density rho 0.97-0.98 over sampled levels | integer parameter not typed in the catalog |
| X4 edit safety | 240/240 injected stale, locked, invalid edits refused; 80/80 controls accepted | one CLI principal; locks were flags in the submitted score | none | none |
| X5 roundtrip | fixtures 19/20 identical; generated 2/24; 2,521 lost events, all same-pitch overlaps | decompiler warns on each loss | none | engines emit overlaps MIDI cannot hold |
| X6 metric behaviour | 5 of 5 testable pitch metrics moved as predicted; 2 misassigned; 1 not exposed | none | accent alignment moved >0.05 in 13/24 under velocity scaling | metric reads velocity |
| X7 Pareto vs composite | 0.68 of non-dominated candidates outside composite top 3 | none | random ranking 0.70 (P = 0.15): no difference shown | fixed genre weight |
| X8 replay | 183/183 valid, byte-identical, identical to recorded hash; 181/183 roundtrip identical; 8 notes lost | compile accepts constructs it does not realise (79/183) | parser vs LLM key coverage on 30 tuning prompts, descriptive | small code distance explains cross-build identity |

- **Table 2: X8 denominator flow** (required by REV-04 and review section 1.2 item 3):

| Step | Count | Note |
|---|---|---|
| Recorded cells | 229 | 111 Claude, 118 Qwen; one model answer per cell |
| No accepted plan | 46 | 37 output budget or tool protocol, 4 syntax, 3 unknown names, 2 other checks |
| Accepted with no repair turn | 48 | some made tool calls inside the loop |
| Accepted after one repair turn | 77 | product allows one |
| Accepted after two repair turns | 58 | beyond the product limit; harness sent full diagnostics, product sends codes only |
| Replayed on the pinned build | 183 | conditioned on earlier acceptance; not a feasibility rate |
| Scored for stated attributes | 176 | seeds 2026 and 7; 7 seed-99 Qwen plans enter other measures only |

- Earlier negative results (MG-286 opposite to its H2; MG-287 metric failures) and the provider failure catalogue:
  **Observed**, one run per cell, no model comparison.

### 2.8 Section 6. Results: RC1 exploratory runs

No text is written here before the runs end. The section has fixed slots only:

- **[RC1 SLOT C: run and coverage inventory.]** Planned, attempted, completed, valid, failed, skipped and not-run
  counts per entry and per arm; unique MIDI files; duplicates; seeds; models and versions; cost where known. From the
  Round 8 run inventory. Run attempts, compositions, seeds, variants, tracks and files are counted separately.
- **[RC1 SLOT D: product tests and censuses.]** E01, E07, E26, E34, E35, E36, E41, E46, E49 and the other check,
  census and by_construction entries. Label **Product test** or **Observed**. Never moves a claim.
- **[RC1 SLOT E: registered contrasts.]** The 17 entries registered as primaries (E02 ... E63). For each: estimate,
  interval, raw and Holm-adjusted p as computed, the registered outcome category as a historical fact, and the label
  **Exploratory association**. Grades from `v2/decision-rules.md` go to the technical report as a record, not to the
  main text (lead decision, reversible).
- **[RC1 SLOT F: re-analyses of recorded X8 units.]** E56, E57, E58. Describe only.
- **[RC1 SLOT G: paid supplement and RP-031.]** Arms A+B, D and C as run under items 32-35; cost per arm; failures.
  Exploratory, no significance test for RP-031 (per its protocol).
- **[RC1 SLOT H: not run or not estimable.]** Every entry or part that did not run (E32 part 2 is already declared),
  with its reason. Not counted as an exclusion unless registered as one.
- Each RC1 result names any deviation item that touches it, beside the result (items 26-31 require this).

### 2.9 Section 7. What the evidence does and does not reach (discussion)

- Principal positive finding and principal negative finding side by side, in the main text.
- Per pipeline step (plan, structure, tools, revision, metrics, re-execution; the six focus claims C01, C02, C05, C06,
  C13, C20 of `v2/narrative-plan.md`): one paragraph each, split into **Literature**, **Observed**, **Exploratory
  association**, **Post-hoc explanation** and **Untested hypothesis**. C04 stays an open question.
  **[RC1 SLOT I: one sentence per step on what RC1 adds, written after SLOT C-H are filled.]**
- Alternative explanations and falsifying conditions for each step (from the REV-08 Toulmin fields).

### 2.10 Section 8. Limitations

- From `v2/limitations-prerun.md` and manuscript Section 8, merged and deduplicated. One host, one team, own metrics
  and briefs, internal registration, template briefs, genre imbalance, X8 selection on acceptance, harness and product
  repair differ, indirect literature (REV-02: directness lowered for 50 links), simulated reviews only.
  **[RC1 SLOT J: limitations that appear only in the run outputs.]**

### 2.11 Section 9. Claims not made

The list in section 3 of this plan, verbatim.

### 2.12 Section 10. What the $400 study should test

- **Untested hypothesis** only. The candidate questions, why each was kept or rejected, and what RC1 suggests about
  feasibility and variance, never about which answer is expected. Details live in `candidate-studies.md`.
- One sentence: RC1 effect estimates may inform conservative power sensitivity only.

### 2.13 End matter

Disclosures (section 7 of this plan), AI-assistance statement, data and privacy note (no PDFs redistributed; raw
outputs by path and sha256 only), references. The full appendices move to `technical-report.md`.

### 2.14 Where the six kinds of content come from

| Kind | Main-text home | Source today |
|---|---|---|
| Observed behaviour | Sections 3, 5, 6 | manuscript 5, G; `experiments.md`; `exp/x8-results.md`; RC1 inventory |
| Product tests | Sections 3, 6 (SLOT D) | manuscript 3, E; status words `tested-repo`; by_construction entries |
| Exploratory associations | Sections 5, 6 (SLOT E, G) | X2, X3, X7 post hoc; RC1 contrasts; paid supplement |
| Literature | Sections 1, 2, 7 | `assertionoutline.md`, `novelty-matrix.md`, REV-02 verdicts |
| Post-hoc explanations | Sections 5, 7 | manuscript 5.9, G; deviation 22 |
| Untested hypotheses | Sections 7, 9, 10 | `researchquestions.md`, manuscript 6 and H, REV-08 class "external empirical motivation" (58 of 80 reasons) |

---

## 3. Claims not made

The internal paper does not claim:

1. That MidiGenesis makes better music, or music of any stated quality, coherence or creativity, alone or against
   any other system.
2. That a plan language beats direct note writing by an LLM. No such arm ran at matched budget.
3. That a plan which validates or compiles is correct, faithful to the brief, or realised as written (79 of 183
   accepted X8 plans held constructs the compiler validates but does not generate).
4. That models write valid MGL unaided, or any success rate for the product. X8 is conditioned on earlier acceptance,
   with up to two repair turns where the product allows one.
5. That roles, tools, critics or several agents help. Apart from paid supplement arm C against arm D, an exploratory
   contrast held in Section 5.13 (RC1), those comparisons did not run at matched budget.
6. That Claude and Qwen, or any two models, differ in ability.
7. That any metric measures musical quality, or that Pareto or composite selection picks better pieces.
8. That the plan/engine split causes any result. No ablation isolates it.
9. That realised plans have long-range or album-level structure that a listener would perceive.
10. Determinism beyond one machine and build, or for the LLM step. LLM outputs are recorded, not reproducible.
11. Independent reproduction. Same-team reruns are repetitions, not reproduction.
12. Edit safety beyond the paths tested (one CLI principal in X4), or safety of AI-proposed edits in general.
13. A privacy guarantee, or that no data leaves the machine, beyond what a run observed.
14. Tamper-evident provenance, or note-level attribution of who wrote what.
15. Originality, freedom from memorised melodies, or legal non-infringement.
16. Novelty of the architecture as a whole, or that any component is "first". Prior art exists for each part.
17. That literature about other systems is evidence about this one.
18. That any RC1 result is confirmatory, or that a registered primary "supports" a claim beyond its exploratory
    estimate.
19. That simulated, AI-assisted reviews are peer review.
20. That RC1 data are a fresh test set for the $400 study. Data seen in RC1 are never reused as a holdout.

---

## 4. Architecture figure (Figure 1)

```mermaid
flowchart LR
    B["Brief<br/>(prose or structured)"] --> T["Extracted target<br/>key, tempo, metre, length, genre"]
    T --> P["Plan written by LLM<br/>(or rule parser offline)"]
    P --> V{"MGL validation<br/>syntax, names, ranges"}
    V -- "rejected" --> R["Repair turn<br/>(product: at most 1)"]
    R --> V
    V -- "rejected after repair" --> X["Refused<br/>(no silent offline fallback)"]
    V -- "accepted" --> E["Seeded procedural engines<br/>compile plan + seed"]
    E --> M["Multitrack MIDI export"]
    M --> A["Symbolic metrics and lint<br/>(diagnostics, not quality)"]
    E --> W["Song workspace<br/>revision, locks, stale refusal"]
    W --> M
    M -. "decompile then recompile<br/>(serialises notes, not the plan)" .-> E
```

Caption (plain): the brief becomes explicit targets; an LLM (or, offline, a rule parser) writes a plan; the plan is
validated, repaired at most once in the product, or refused; seeded engines write the notes; the workspace commits
revisions; MIDI is exported and measured. Dotted: the roundtrip used in X5 and X8.

---

## 5. Acceptance flow table (Table 1)

"Status" says whether a stage's property holds by construction (product test), was measured (observed), or is a
hypothesis. RC1 entries in the last column are those registered to bear on the stage; their results are not
anticipated here.

| Stage | Input | Output | Acceptance check | On failure | Status | Evidence so far | RC1 entries bearing on it |
|---|---|---|---|---|---|---|---|
| 1. Brief to target | prose or structured brief | key, tempo, metre, length, genre | parser recognises the field | default value; genre fell back silently to progressive_trance (X2) | observed, with a known silent fallback | X2 post hoc; X8 measure 5 (parser missed two key phrasings) | E42, E57, E63 |
| 2. Target to plan | targets plus prompt | MGL text | none at this stage | none | hypothesis (that plans are faithful to the brief) | X8 metadata copying (descriptive) | E02, E52, paid supplement |
| 3. Plan validation | MGL text | accepted plan or diagnostics | syntax, name resolution, parameter ranges | diagnostics returned | product test | X8: 183 of 229 accepted after up to two turns; X1 compile repeats | E05, E35, E49 |
| 4. Repair | diagnostics (codes, locations) | revised plan | revalidation | refusal after one turn; no silent fallback | product test (limit); benefit is a hypothesis | harness used two turns with full hints, product one with codes | E29, E50 |
| 5. Compile | accepted plan and seed | note events | engine preconditions | compile error (2 of 229 recorded cells) | product test; repetition observed | X1 72/72, 60/60; X8 183/183; 79/183 constructs not realised | E01, E26, E41, E46 |
| 6. Workspace commit | proposed change, base revision | new revision | stale revision, lock, validity | refused | product test (one CLI principal) | X4 240/240 refused, 80/80 accepted | E06, E08, E34, E36 |
| 7. MIDI export | note events | Standard MIDI File | writer rules | same-pitch overlaps cannot be represented | observed defect | X5 2,521 events lost on roundtrip, each warned; X8 8 notes | E07 |
| 8. Metrics | MIDI or score | metric values, Pareto set | metric registered and exposed | missing metric (39 of 110 exposed at the pin) | observed; validity per metric is a hypothesis until tested | X6, X7; MG-287 failures | E09, E10, E11, E39, E43, E44, E59, E64 |
| 9. Album | several songs | album revision, duplicate check | near-duplicate guard | the auto album loop writes no album revision, so part 2 cannot be scored | observed limit | deviation items 29, 30 | E31, E32 |

---

## 6. Consolidation map

### 6.1 Proposed final research documentation set (11 files)

All in `docs/lab/paper/` unless noted. Plain Markdown. Data, scripts and generated registers are not documentation;
their history stays in git, and anything still read by code moves with the code in Round 8.

| # | File | Contents |
|---|---|---|
| 1 | `paper/README.md` | Reader guide; status banner; what each label means; where history lives (commit SHAs per removed file); data, privacy and source-cache rules; RC1 closeout record (sign-off, counts, archive locators) |
| 2 | `paper/manuscript.md` | Internal RC1 paper, main text only (section 2 of this plan) |
| 3 | `paper/technical-report.md` | Everything the main text points to: system details, method details, per-experiment detail (X1-X8, each RC1 entry), full related work, historical grades under `v2/decision-rules.md`, verification notes |
| 4 | `paper/assertionoutline.md` | Complete claim appendix: 20 claims, 80 reasons, each with Toulmin fields (proposition, warrant, assumptions, falsifier, class, disposition), counted links with REV-02 verdicts, strongest counterargument and red-team disposition |
| 5 | `paper/experiments.md` | Run and coverage inventory and methods audit: X1-X8 and every RC1 entry, planned/attempted/completed/failed/not-run, denominators, artifact paths and sha256, registration chronology |
| 6 | `paper/deviations.md` | The single disclosure log, items 1-34 and later (append-only) |
| 7 | `paper/sources.md` | Source register and bibliography in one: every work, identity, edition, directness, access class; literature method (protocol, search design, access, screening counts); REV-01 archive reconciliation summary |
| 8 | `paper/reviews.md` | Review record: every review wave and audit summarised with its findings and actual dispositions (not "closed"); the advisory review of 2026-12-07 and the REV-01..18 outcomes |
| 9 | `paper/candidate-studies.md` | Candidate-study register for the $400 study: questions, designs, units, baselines, kept and rejected designs with reasons; reproduction principles |
| 10 | `paper/findings-backlog.md` | Research findings handed to engineering (defects and optimisations) with evidence and acceptance tests, and each one's current disposition |
| 11 | `docs/lab/songwriter-guide.md` | Practical guide: how an AI (in-app Claude, local Qwen, Claude Code over MCP/CLI) makes songs and albums with MidiGenesis; measured engine notes |

Count: **11 files.**

### 6.2 Map of every current file

Actions: **keep** (stays, rewritten as needed), **merge into X** (content moves, then the file is deleted), **delete**
(history stays in git). Nothing is archived. "After readers move" means code or tests read the file by name
(`tests/r6/paper/*`, `scripts/experiments/citations.py`, `tests/evidence/claims/oracle.py`, `tools/ledger/repath.cpp`
and others); the deletion waits until Round 8 repoints or replaces those readers. Registration files (`deviations.md`,
`v2/deviation-log.md`, and paths named by `*frozen.json`) are changed only with explicit owner or PM approval under the
Round 8 ruling; this map proposes, it does not authorise.

#### `docs/lab/paper/` top level

| Current file | Action | Note |
|---|---|---|
| `README.md` | keep (file 1) | rewritten for the 11-file set |
| `manuscript.md` | keep (file 2) | main text only; appendices A-J move to file 3 |
| `assertionoutline.md` | keep (file 4) | stops being generated by `tools/integrate.py`; hand-maintained or rendered by a C++ tool in Round 8 |
| `experiments.md` | keep (file 5) | read by tests; path unchanged |
| `deviations.md` | keep (file 6) | registration file; append-only |
| `SOURCES.md` | merge into `sources.md` | rename only; the content becomes file 7 |
| `handoff.md` | merge into `findings-backlog.md` (proposals 1-9) and `README.md` (status) | dated 2026-12-03, superseded |
| `scope.md` | merge into `manuscript.md` Section 1 and `README.md` | venue list dropped (internal paper) |
| `researchquestions.md` | merge into `candidate-studies.md` | primary question quoted in the manuscript |
| `argument-map.md` | merge into `assertionoutline.md` (thesis and claim links) | |
| `counterarguments.md` | merge into `assertionoutline.md` | one counterargument block per claim |
| `novelty-matrix.md` | merge into `technical-report.md` (full) and `manuscript.md` Section 2 (one table) | |
| `baseline.md` | merge into `technical-report.md` (system at the pin) | |
| `adversarial-review.md` | merge into `reviews.md` | |
| `validation-report.md` | merge into `reviews.md` | generated view |
| `final-audit.md` | merge into `reviews.md` | |
| `manuscript-node-audit.md` | merge into `reviews.md` | |
| `redteam-register.md` | merge into `assertionoutline.md` (dispositions) and `reviews.md` (counts) | |
| `protocol.md` | merge into `sources.md` (method) | |
| `search-design.md` | merge into `sources.md` (method) | |
| `seed-literature.md` | delete | search seeds only; superseded by the register |
| `bibliography.bib` | merge into `sources.md` | after readers move (`citations.py`) |
| `sources.json`, `sources.csv` | merge into `sources.md` | data; after readers move |
| `evidence-register.json` | merge into `assertionoutline.md` and `sources.md` | data; after readers move |
| `claim-evidence-matrix.csv` | merge into `assertionoutline.md` | data |
| `redteam-register.json` | merge into `assertionoutline.md` | data |
| `screening.csv`, `search-log.jsonl`, `access-probes.jsonl` | merge into `sources.md` (counts and method only), then delete | data |
| `preregistration.json` | merge into `experiments.md` (registration chronology); delete after readers move | data; the X1-X7 registration commit stays citable by SHA |
| `artifact-manifest.json` | merge into `experiments.md` (paths and sha256) | data; after readers move |
| `ledger.json` | delete | research work items; replaced by the RC1 closeout record in `README.md` |

#### `docs/lab/paper/` subfolders

| Current files | Action | Note |
|---|---|---|
| `argument-nodes/C01.md` .. `C20.md` (20) | merge into `assertionoutline.md` | Claim (final), qualifiers, warrant per claim |
| `evidence/literature/` (357 files: `C##.json`, review, red-team, screening and search-log records, README, WORKER-BRIEF, candidates) | merge into `assertionoutline.md` (verified links) and `sources.md` (method, counts); delete | authoritative today; after readers move |
| `archive/review-wave1/` (26), `archive/review-wave2/` (32) | merge into `reviews.md`; delete | |
| `archive/reread-audit/` (45) | merge into `reviews.md`; delete | |
| `exp/*.py`, `exp/briefs.json`, `exp/x8-plan.md`, `exp/x8-results.json` | delete | X1-X8 scripts and data, history in git; numbers already in `experiments.md`; after readers move (`briefs.json`, `stats.py`, `x12_run.py` are referenced) |
| `exp/x8-results.md` | merge into `technical-report.md` (X8 detail) | |
| `exp/__pycache__/`, `tools/__pycache__/` | delete | untracked build residue if present |
| `tools/*.py` (7) | delete | replaced by C++ in Round 8 (R8 plan); after readers move |

#### `docs/lab/paper/v2/`

| Current file | Action | Note |
|---|---|---|
| `README.md` | merge into `README.md` | |
| `narrative-plan.md` | merge into `manuscript.md` (Section 7 structure) | |
| `sections-5-7-draft.md` | merge into `manuscript.md` Section 6 and `technical-report.md` | placeholders become RC1 slots |
| `placeholders.md` | delete | fill aid; no longer needed once slots are filled |
| `decision-rules.md` | merge into `technical-report.md` (historical grading rules); delete only with owner approval | frozen by sha256 in an RP-184 status record; owner decision of 2026-12-07 kept it untouched |
| `regrade-worksheet.md`, `regrade-worksheet.csv` | merge into `technical-report.md` (historical grades) | |
| `limitations-prerun.md` | merge into `manuscript.md` Section 8 | |
| `deviation-log.md` | merge into `deviations.md` | registration file named in `repath.cpp`; same rows already appear in both logs; needs owner approval and an engineering change to the registration list |
| `equivalence-checklist.md` | merge into `experiments.md` (methods audit) | read by tests; after readers move |
| `reproduction-plan.md`, `reproduction-rules.md` | merge into `candidate-studies.md` (reproduction principles) | Round 8 plan: "useful comparison principles, not an RC1 gate"; read by tests |
| `rp031-protocol.md`, `paid-supplement-draft.md`, `paid-supplement-row-draft.md`, `rp031-stage1-commands.md` | merge into `experiments.md` (registered text quoted with its sha256) | protocol hashes are cited by deviation items 32-35; delete only after the quote is checked against the hash |
| `factcheck-brief.md`, `redteam-brief.md` | merge into `reviews.md` (method) | |

#### `docs/lab/research-review.md` and `docs/lab/research-review-audit/`

| Current file | Action | Note |
|---|---|---|
| `research-review.md` | merge into `reviews.md` | the review text quoted in full as a dated record |
| `rev01-archive-reconciliation.md`, `rev01-link-ledger.csv` | merge into `sources.md` | |
| `rev02-source-audit.md`, `rev02-fixes-C01..C20.md` (20), `rev02-link-verdicts.csv` | merge into `assertionoutline.md` (verdict per link) and `reviews.md` (summary) | |
| `rev05-manuscript-edits.json`, `rev07-manuscript-edits.json`, `rev08-manuscript-edits.json`, `rev17-edits.json`, `rev17-findings.csv`, `rev07-matrix-check.csv` | merge into `reviews.md` (dispositions), then delete | edits already applied to the manuscript |
| `rev08-toulmin.json` | merge into `assertionoutline.md` (Toulmin fields per reason) | |
| `rev06-16-internal-paper-plan.md` (this file) | merge into `reviews.md` once done | |

#### Research-owned `docs/lab/` top-level notes

| Current file | Action | Note |
|---|---|---|
| `songwriter-guide.md` | keep (file 11) | |
| `engine-cookbook.md` | merge into `songwriter-guide.md` | measured engine sweep, labelled as such |
| `production-strategy.md` | merge into `songwriter-guide.md` | song and album strategy |
| `ai-songwriting-agenda.md` | merge into `candidate-studies.md` | research agenda |
| `mcp-trial.md` | merge into `technical-report.md` (exploratory observations) | |
| `literature-llm-composition.md` | delete | superseded by the paper's literature records |
| `engineering-plan.md` | merge into `findings-backlog.md` | historical proposals of 2026-12-02 |
| `pipeline-map.md` | delete | historical map at `a52136ad` |
| `clean.md` | merge into `reviews.md` (proposal and outcome) | cleanup proposal of 2026-12-07 |
| `keep_songs.py` | delete | becomes `mg_evidence keep-songs` (R8-50); after readers move |
| `promoted.json` | delete from the documentation set | MG-255 preset data; engineering decides its home |
| `README.md` | not in the research set | lab-wide index with engineering rows; its research rows point to `paper/README.md` |
| `macos.md` | not in the research set | Mac session channel; engineering-owned in practice |

Not mapped here: the research-owned subfolders (`round6/`, `round7/`, `round8/`, `songs/`, `songs2/`, `ep-pilot/`,
`p1/`, `cycles/` and others) and `pdf/`. `round6/experiments-r6.md` is a registration file. They need their own map in
the Round 8 documentation phase; the 8-12 total is reached only when that map also lands.

---

## 7. Disclosures that must appear

Each item is named in the internal paper beside the result it touches, and summarised in Section 4 (Method). Items
26-31 are on `research/paper`; items 32-35 are on `main` (appended 2026-12-09) and reach this branch at the next main
merge. Wording in the paper is a short faithful summary; `deviations.md` keeps the verbatim text and approvals.

| Item | Date | What must be said | Where in the paper |
|---|---|---|---|
| 26 | 2026-12-08 | The Round 7 move of the analyses from Python to C++ was compared old against new on development, synthetic, planted and intermediate inputs only. Open comparisons are deviations: E04 (D2), E07 (D3), E13/E56/E58 (D5, D20, D22), E15 (D7), E17 (D8), E32 (D10), E44 (D14), E49 (D16, registered fuzz seeds used in development runs), E50 (D17), E51 (D18), E57 (D21). | Method; beside each named entry |
| 27 | 2026-12-08 | E32: engineering once ran the album near-duplicate guard by hand on registered song main-01 with five planted copy types; every pair was flagged; no statistic computed. | Beside E32 |
| 28 | 2026-12-08 | E04: a product test planted a transposed copy into main-01 with E04's registered seed and checked detection on every test run from 2026-12-06; one of 672 positives seen as pass or fail. | Beside E04 |
| 29 | 2026-12-08 | E32 part 2 declared not run before the freeze: the offline album loop writes no album revision, so no unit can be scored. Secondaries are not estimable, not exclusions. | Beside E32; SLOT H |
| 30 | 2026-12-08 | E31 and E32: the album loop ran 30 times on registered brief clean-4 during development; only exit codes were seen; outputs removed unread. | Beside E31 and E32 |
| 31 | 2026-12-08 | E47: a core test scored 2 of 288 registered pairs on main-01 at the registered seed and printed tallies to local logs, which were left unread. | Beside E47 |
| 32 | 2026-12-09 | Paid supplement and RP-031: every paid request uses `--timeout 600` instead of the default 300 s; a request unanswered at 600 s is failed and never resent. Decided before any paid call. | Method; SLOT G |
| 33 | 2026-12-09 | Paid supplement: stage 2's n uses the share balance less a 1.00 USD margin, capped at 30; it can only lower n. | Method; SLOT G |
| 34 | 2026-12-09 | Arm C admitted on measured cost, not the per-cell worst case (46.70 USD per brief). Stage 1 runs A+B and D as registered, then C on P001-P006 under the same 40 USD cap with a twice-the-largest-cost start rule; decided after the no-send dry run and before any paid call; results exploratory. | Method; SLOT G |
| 35 | 2026-12-09 | RP-031 and paid supplement: the model is pinned to `claude-opus-5-5` (the newest Opus on 2026-12-09) by step 0's preflight, `--model` on every line, the key ring's refusal of unknown models, and a per-line served-model check, not by a live `connect` selection; decided before any paid call; results exploratory. | Method; SLOT G |

Also required, from earlier items and the record: the internal X1-X7 registration (committed about 11 minutes before
the first run), the X4 harness committed after its run (item 8), unlogged `analyze` runs (item 9), the X8 pre-plan
look and post-hoc analyses (item 22), the regenerated recorded corpus (items 23-25), and that all reviews were
simulated, AI-assisted passes.

---

## 8. Open points for the research lead and PM

1. Report registered RC1 grades (`v2/decision-rules.md`) only in the technical report, as history. Lead decision,
   reversible; it follows Round 8 section 2.1 and keeps the frozen rules unchanged.
2. Merging `v2/deviation-log.md` into `deviations.md`, and deleting `v2/decision-rules.md`, touch registration or
   frozen-by-hash files. Both need the owner's words and an engineering change to `tools/ledger/repath.cpp`'s list.
3. Deletions marked "after readers move" wait for Round 8 to repoint the tests and scripts that read those paths.
4. The 8-12 file total holds only if the research-owned subfolders get their own map (section 6.2, last paragraph).

---

## Corrections 2026-12-09

The REV-17 delta check (`rev17-delta-check.md`, fixes 1-3) found that this plan said no arm compared roles with one
generalist at matched budget. The paid supplement registers arm C (the role route) against arm D (k one-shot plans at
a matched median cost) (`v2/paid-supplement-draft.md:24-25`, `:31`). Deviation item 35 now exists on `main`.

1. Section 1.1. Old: "No arm compares plans with direct note writing, roles with one generalist, or models with each
   other at matched budget." New: "No arm compares plans with direct note writing, or models with each other, at
   matched budget. One registered contrast does compare roles with one-shot plans at a matched median cost: paid
   supplement arm C (the role route) against arm D (k one-shot plans). It is part of RC1, is exploratory, and is held
   in Section 5.13."
2. Section 1.3, sentence 5. Old: "Whether plans, roles, tools or models help at matched cost is untested; the $400
   study is designed to test it." New: "Whether plans, roles, tools or models help at matched cost is not shown. One
   exploratory contrast, paid supplement arm C against arm D, is held in Section 5.13 (RC1); the $400 study is designed
   to test the question."
3. Section 2.8, SLOT G. Old: "as run under items 32-34". New: "as run under items 32-35".
4. Section 3, claim 5. Old: "That roles, tools, critics or several agents help. Those comparisons did not run at
   matched budget." New: "That roles, tools, critics or several agents help. Apart from paid supplement arm C against
   arm D, an exploratory contrast held in Section 5.13 (RC1), those comparisons did not run at matched budget."
5. Section 6.2, row `rp031-protocol.md` etc. Old: "cited by deviation items 32-34". New: "cited by deviation items
   32-35".
6. Section 7, opening paragraph. Old: "items 32-34 are on `main`". New: "items 32-35 are on `main`".
7. Section 7, table. Old: no row for item 35. New: a row for item 35 (model pinned to `claude-opus-5-5` without a live
   `connect` selection; decided before any paid call; Method; SLOT G).

Claim 2 of Section 3 ("No such arm ran at matched budget", plans against direct note writing) is unchanged: arm D is
one-shot plans, not direct note writing.
