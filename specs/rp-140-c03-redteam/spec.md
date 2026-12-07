# Feature Specification: Red team C03, systematic opposing literature review (RP-140)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-140, kind redteam, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-140 (spec dir specs/rp-140-c03-redteam): Red team C03 - systematic opposing
literature review against claim C03 'Procedural generators complement general-purpose LLMs without requiring
specialized model training' (reasons R1 rules encode known constraints; R2 parameters permit controlled variation; R3
algorithm families have differing inductive biases; R4 seeded sampling enables reproducible exploration). Blind phase
from claim/reason text and scope.md only ... Unblinded phase: audit lit/C03.json selection ... output
docs/lab/paper/evidence/literature/redteam-C03.json. No git writes, no edits to lit/C03.json, argument nodes or ledger."

## Context (blind inputs only)

Blind inputs read: `docs/lab/paper/scope.md`; from `docs/lab/paper/evidence/literature/C03.json` only the fields `claim_text`,
`revised_claim` and each reason's `text` / `revised_text`. Nothing else of C03 (links, contrary, notes,
argument_note, screening, search logs, argument node, counterarguments.md, review files) is read until Phase 2.

- Claim C03: "Procedural generators complement general-purpose LLMs without requiring specialized model training."
- R1: Because rules encode known constraints.
- R2 (revised): explicit parameters of training-free procedural generators (affect settings, target tension profiles,
  one small form-ending case study) are followed with measured or checked correspondence between setting and output.
- R3: Because algorithm families have differing inductive biases.
- R4 (revised): seed-controlled randomness is a substantial source of outcome variance; recording the seed is
  necessary (not sufficient) for reproducing a run, and sampling several seeds makes comparisons fair.

## Negations (blind, written before any search)

- **N0 (claim level)**: General-purpose LLMs do not need procedural generators: either LLMs alone (text/ABC/MIDI-token
  output, prompting, agents without music engines) match or beat LLM+procedural pipelines, or specialized trained
  models (fine-tuned symbolic LLMs, end-to-end music transformers) are required for competitive output, so "without
  specialized training" costs quality. Evidence: head-to-head comparisons of LLM-only vs LLM+tool vs fine-tuned music
  models; failures of LLM+tool music agents; surveys concluding training is needed.
- **N1 (R1)**: Rules do not reliably encode the relevant constraints: rule sets are incomplete, brittle, conflicting or
  style-bound (knowledge-acquisition bottleneck); rule-based output is rated worse than learned or human output;
  learned models internalise the same constraints (e.g. voice-leading, harmony) without rules. Evidence: listening or
  metric comparisons rule-based vs learned; surveys of expert-system limits; rule-violation analyses of learned output
  showing learned models comply comparably.
- **N2 (R2)**: Parameters do not yield controlled variation: setting-output correspondence is weak, unmeasured or not
  perceived; parameters interact; learned conditional models give equal or better control (attribute conditioning,
  text-to-music control accuracy). Evidence: controllability measurements with low adherence; perceptual null results
  for parameter manipulation; learned-control benchmarks exceeding procedural control.
- **N3 (R3)**: Differing inductive biases are not shown to produce complementary or better results: families converge
  on similar output, differences are not measured, hybrid/ensemble combination gives no gain, or a single family
  (end-to-end deep model) dominates. Evidence: comparative evaluations across algorithm families; hybrid null results;
  surveys stating comparisons are absent or inconclusive.
- **N4 (R4)**: Seeding does not deliver reproducible exploration: runs are irreproducible despite seeds (GPU/library
  nondeterminism, hosted-LLM nondeterminism at temperature 0), seed choice can be gamed (seed hacking), and seed
  variance is small relative to other factors, or reproducibility of music-generation research fails for other reasons
  (missing code, data, evaluation). Evidence: reproducibility studies, nondeterminism measurements, replication failures.

## Preregistered queries (written before any query is run)

Sources: OpenAlex works search (including arXiv works indexed by OpenAlex) for every query; Crossref works search for
the queries marked (X). Top 15 hits per query per source are screened.

### Claim level (C)
1. large language model symbolic music generation evaluation (X)
2. LLM music composition fine-tuning versus prompting
3. ChatGPT music generation limitations failure
4. large language model ABC notation music generation benchmark
5. LLM agent music composition tools
6. text-to-MIDI generation large language model
7. hybrid neural symbolic music generation rule-based
8. general-purpose language model music theory reasoning failure (X)

### R1 rules encode known constraints
1. rule-based music composition limitations (X)
2. expert system algorithmic composition evaluation
3. knowledge-based music generation brittleness
4. rule-based versus neural music generation comparison listening test
5. constraint programming music composition evaluation
6. voice leading rules learned neural network Bach chorales (X)
7. algorithmic composition survey
8. computational creativity music generation rules failure
9. music theory constraints deep learning generation violations

### R2 parameters permit controlled variation
1. controllable music generation evaluation attribute control accuracy (X)
2. rule-based music emotion generation valence arousal evaluation
3. parameter control algorithmic composition perception listening
4. music generation control adherence null result
5. tension profile music generation evaluation
6. controllability symbolic music generation benchmark
7. affective algorithmic composition evaluation survey
8. user control generative music system study
9. music structure form control generation evaluation (X)

### R3 algorithm families have differing inductive biases
1. comparison of algorithmic composition methods evaluation (X)
2. Markov model versus neural network music generation comparison
3. evolutionary algorithm music composition limitations
4. ensemble hybrid music generation models comparison
5. inductive bias music generation models
6. deep learning music generation survey
7. symbolic music generation benchmark evaluation models
8. grammar-based music generation evaluation
9. no free lunch algorithmic composition

### R4 seeded sampling enables reproducible exploration
1. random seed variance deep learning reproducibility (X)
2. nondeterminism large language model temperature zero
3. reproducibility music information retrieval research
4. reproducibility crisis machine learning replication failure
5. seed sensitivity evaluation generative models
6. GPU nondeterminism training reproducibility
7. reproducibility music generation evaluation
8. LLM output variability repeated runs determinism (X)
9. replication study music generation

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults from the red-team brief (no owner questions asked).

- Q: What does a screener read to assign a stance to a hit? → A: Title plus the OpenAlex abstract (reconstructed from
  the inverted index) when present; title only otherwise, with stance `irrelevant` unless the title alone shows bearing.
- Q: May queries be added after the search starts? → A: Yes, but only as supplementary queries logged with
  `"preregistered": false` and reported separately; they never replace a preregistered query and are excluded from the
  preregistered base rate.
- Q: Which screened works are included as evidence? → A: Works with stance opposes or mixed that bear directly on a
  negation, plus the strongest supporting works needed for a fair base rate (surveys, comparisons); capped at what can
  be verified with full text; others excluded with a recorded reason (off-topic, duplicate, no access, not evaluative).
- Q: What if no open-access full text exists for a needed work? → A: Exclude it from `evidence` (reason "no OA full
  text") unless the locator is verifiable from an OA landing page or OA author copy; never bypass paywalls.
- Q: How is the base rate counted? → A: Unique works per reason (deduplicated by work key within the reason), over all
  preregistered queries and sources; claim-level (C) rows are reported as their own base-rate entry.

### Session 2026-12-03 (checklist review, after delivery)

- Q: Which query types must each reason's preregistered set cover? → A: Failure or limitation terms, a comparison or
  benchmark term, a survey term and neutral evaluation terms for every reason; null-result and replication terms where
  the reason's negation names them (R2 q4 "null result"; R4 q4 and q9 replication). R1 and R3 carry no explicit
  null-result or replication query; this is a recorded limitation of the preregistration (the sets cannot change after
  the first query), partly offset by the comparison queries (R1 q4, R3 q1-q2) that surface null comparisons.
- Q: Do the revised reason texts in Context match the blind-input fields exactly? → A: Context gives condensed
  paraphrases of the `text`/`revised_text` values read on 2026-12-03 before the first query; the negations were written
  against those values. The fields changed later (RP-046..RP-049 convergence; C03-R3 replaced), which is why the
  replaced R3 got its own blind supplementary round (`r3-supplement.md`).
- Q: What must each verdict carry? → A: stands: the reason the opposing case fails; narrow: the scope kept and the
  proposed wording; concede: the conceded text; drop: the failing reason. Every verdict also carries a must_answer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each of C03's four reasons and the claim, the strongest evidence-based case against it,
built without seeing which sources C03 already cites, so that the argument node (RP-120 / C03 argument feature) must
answer an independent opposition rather than its own selection.

**Why this priority**: The owner requires every claim to be tested against the opposite argument; this is the core
deliverable.

**Independent Test**: Read `redteam-C03.json` reasons[*].negation, opposing_argument and evidence; every evidence item
has identity, locator, a quote under 15 words, numbers, direct/indirect and music_domain.

**Acceptance Scenarios**:

1. **Given** the blind inputs only, **When** the negations and queries are written, **Then** they appear in this spec
   before the first logged query timestamp.
2. **Given** the queries, **When** they are run, **Then** every call appears in `search-log-redteam-C03.jsonl` with hit
   counts and every screened work appears in `screening-redteam-C03.csv` with stance and decision.
3. **Given** an included work, **When** it is cited, **Then** its OA full text (if any) is cached in docs/pdf with a
   sha256, and the locator was read.

### User Story 2 - Selection audit (Priority: P1)

After the blind phase, the lead needs an audit of `lit/C03.json`: missed contrary works, cherry-picked or overstated
links, generous directness labels, base-rate plausibility, and a verdict per reason with proposed wording.

**Independent Test**: reasons[*].audit is filled and each verdict is one of stands / narrow / concede / drop with
proposed wording.

**Acceptance Scenarios**:

1. **Given** the red-team corpus, **When** C03's links and contrary entries are compared, **Then** each missed contrary
   work is named with work_key and locator.
2. **Given** the audit, **When** a verdict is given, **Then** it names why the opposition fails (stands), the scope
   (narrow), the conceded text (concede) or the failing reason (drop).

### Edge Cases

- A query returns fewer than 15 hits: screen all, log the actual count.
- Duplicate hits across queries: screened once per reason (first occurrence), counted once in the base rate.
- No open-access full text: the work may be included only if the abstract/landing page carries the locator; mark
  `pdf_path` null and note the limitation; prefer works with OA text.
- A source mixes stances (e.g. rule-based is competitive on one metric, worse on another): stance `mixed`.
- A query hit is a C03 source (unknown during blind phase): screened on its merits like any other.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Negations and at least 8 preregistered queries per reason MUST be in this spec before the first query.
- **FR-002**: Every search call MUST be logged as one JSON line `{"ts","rp":"RP-140","reason","source","query","hits","screened"}`.
- **FR-003**: At least the top 15 hits per query MUST be screened into the CSV with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`.
- **FR-004**: Base rate per reason (screened / opposes / supports / mixed) MUST be reported, counting unique works per
  reason over preregistered queries only; supplementary queries are logged with `"preregistered": false`.
- **FR-005**: Every included work MUST be verified: OpenAlex identity plus Crossref or DataCite (or arXiv id), OA PDF in
  docs/pdf with sha256, locator read, method/sample/result with numbers, quote under 15 words, direct flag under the
  paper's convention, music_domain flag.
- **FR-006**: The opposing argument per reason MUST use only verified evidence and pass the "why?"/"because" tests.
- **FR-007**: Phase 2 MUST audit lit/C03.json, review files, argument node C03 and counterarguments.md C03 section and
  report missed contrary, cherry-picking, overstated links, directness disputes and base-rate comment per reason.
- **FR-008**: Each reason MUST get a verdict (stands / narrow / concede / drop), proposed wording and a must_answer.
- **FR-009**: Output `docs/lab/paper/evidence/literature/redteam-C03.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-010**: No writes outside the spec dir, the three red-team lit files (plus the three `redteam-C03-R3` files of
  the supplementary R3 round, `r3-supplement.md`) and new PDFs in docs/pdf; no git writes; no Semantic Scholar, no
  paywall bypass, no LLM/provider calls; the OpenAlex key only in the Authorization header, never printed, logged or
  written to any file.
- **FR-011**: Opposing arguments MUST weigh representativeness: surveys, meta-analyses, replications and multi-system
  comparisons are preferred over single dramatic cases, and a single case is labelled as such.
- **FR-012**: Downloaded files MUST be treated as untrusted data: never executed, only parsed for text by scripts kept
  outside the download directory.

### Key Entities

- **Query log entry**: timestamp, RP, reason, source, query, hit count, screened count.
- **Screening row**: work key (DOI, arXiv id or OpenAlex id), title, year, reason, stance, decision, exclusion reason.
- **Evidence item**: identity fields, pdf path and sha256, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason verdict**: negation, opposing argument, evidence, audit, verdict, proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason (R1..R4) plus the claim-level set are logged; >= 15 screened works per query (or
  all hits when fewer).
- **SC-002**: 100% of included evidence items carry a locator, a quote under 15 words, direct and music_domain flags;
  100% with OA text carry a sha256 that matches the cached file.
- **SC-003**: Every reason has a verdict and proposed wording; the claim has a verdict, a strongest counterargument and
  proposed wording.
- **SC-004**: `redteam-C03.json` parses; the CSV and JSONL parse line by line.

## Assumptions

- Claim-level negation (N0) results are attached to the reason they bear on most (usually R3, complementarity) and to
  the claim-level verdict; the claim-level queries are logged with reason "C".
- Crossref is run for at least one query per reason as a cross-check; OpenAlex is the primary index.
- Stance is judged against the reason (opposes = evidence for the negation).
- Directness follows the paper's convention: music claims are direct when measured on symbolic music or music
  generation; R4 (reproducibility of seeded runs) counts as direct when measured on generative models or LLM apps,
  with music_domain recorded separately.
- The lead commits; this feature makes no git writes.
