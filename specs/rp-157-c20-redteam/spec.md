# Feature Specification: RP-157 Red team C20 (systematic opposing literature review)

**Feature Branch**: `research/paper` (research ledger feature RP-157; worked in the research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`, branch research/paper; no git writes by the agent; refreshed 2026-12-03)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-157 Red team C20: systematic opposing literature review against claim C20 'An openly documented hybrid platform can serve as a reproducible computational research instrument.' Blind phase from claim text, revised claim, 4 reason texts and scope.md only; negation per reason; >=8 preregistered queries per reason written into the spec before running; log every call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. OpenAlex search budget exhausted today (429): run preregistered queries on Crossref and DataCite (arXiv), Europe PMC if useful, record deviation. Unblind phase: audit lit/C20.json (read only; another agent edits it), review files, argument node C20, counterarguments C20 section; verdict per reason and proposed wording. Outputs: lit/redteam-C20.json, search-log-redteam-C20.jsonl, screening-redteam-C20.csv."

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C20.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C20-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "An openly documented hybrid platform can serve as a reproducible computational research instrument."
The revised claim already narrows to the deterministic offline path (seeded procedural generation, MGL compilation,
export, metrics) being "more repeatable and auditable"; it excludes LLM-dependent outputs (hosted versions cannot be
pinned, outputs vary at deterministic settings) and concedes that repeatability of one pinned configuration does not
establish robustness across seeds, data, model versions or environments.

Reason texts (original / revised, abbreviated):
- **C20-R1**: pinned artifacts enable replication / missing, undeclared or unpinned dependencies and environment drift
  are measured leading causes of failed re-execution; pinning and archiving a complete installable environment
  addresses that failure source (not data, path or nondeterminism failures, nor variance across seeds or data).
- **C20-R2**: interfaces allow component substitution / holding a shared, openly implemented data and evaluation
  interface fixed while swapping one component isolates that component's effect; otherwise implementation and setup
  differences confound comparisons.
- **C20-R3**: negative findings delimit hypotheses (revised text: same).
- **C20-R4**: traceable evidence supports audit / available code, documented settings and recorded derivation trails let
  reviewers and auditors inspect how results were produced.

## Negations (blind, written before any search)

- **N1 (against R1)**: Pinning does not deliver replication. Pinned or containerised environments themselves rot or fail
  to rebuild (base images, package mirrors, unpinned transitive dependencies, hardware/driver drift); even with a fixed
  environment, results differ through nondeterministic numerics, compilers, parallelism and hardware; dependency
  failures are only one cause among data, paths and undocumented steps; and re-running the same pinned artifact is
  repetition, not replication, so it cannot establish that a finding is robust. Evidence: large-scale re-execution
  studies (notebooks, R/Python research code, Docker files) with failure-cause breakdowns where non-dependency causes
  dominate; studies showing Dockerfiles/containers fail to rebuild; bitwise nondeterminism measurements in ML; artifact
  badge studies finding badges do not predict reusability; replication-vs-reproduction methodology papers.
- **N2 (against R2)**: A fixed shared interface does not isolate a component's effect. Components interact
  (non-additive effects, entanglement: "changing anything changes everything"), so a swap measures a component in one
  context only; shared benchmarks and evaluation harnesses induce overfitting, leakage and hidden setup choices;
  re-implementations inside a unified framework diverge from the originals; and implementation details and seeds can
  matter more than the swapped component. Evidence: ML-systems technical-debt analyses, "implementation matters"
  studies, benchmark-lottery / evaluation-harness sensitivity studies, unified-framework re-evaluation studies,
  interaction effects in ablations, music/MIR evaluation validity critiques.
- **N3 (against R3)**: Negative findings do not delimit hypotheses as reported. Null results from small, unpowered or
  single-configuration tests are uninformative (absence of evidence), can reflect implementation bugs rather than a
  false hypothesis, are rarely published or reused (file drawer), and without equivalence tests or power analysis they
  do not bound an effect; a platform's own failure logs are not a test of the hypothesis. Evidence: equivalence-testing
  and power literature, publication-bias measurements, ML negative-result analyses, studies of how null results are
  interpreted.
- **N4 (against R4)**: Traceable evidence does not produce audit. Code and data availability statements are often
  unfulfilled or the shared code does not run; reviewers rarely inspect artifacts; documentation (model cards,
  datasheets, READMEs) is incomplete and inconsistent; provenance trails are voluminous and hard to query; transparency
  is not accountability ("open-washing", transparency ideal limits); and self-produced logs are not independent
  evidence. Evidence: journal-policy effectiveness studies (availability vs reproducibility rates), reviewer artifact
  inspection surveys, documentation completeness audits, provenance usability studies, critiques of
  transparency-as-accountability and of open-washing.
- **Claim level**: A hybrid platform whose distinguishing outputs come from hosted LLMs cannot be a reproducible
  research instrument: hosted model behaviour drifts over time and is nondeterministic even at temperature 0, so the
  reproducible part (the deterministic engine) is not the part the research questions are about; reproducibility of
  the research claims (not of bytes) also needs independent replication, which documentation does not supply. Evidence:
  LLM nondeterminism and drift measurements; ML/MIR reproducibility surveys; open-washing of "open" generative AI.

## Preregistered queries (fixed before the first search call)

Sources (deviation from the ledger acceptance text, see research.md): the OpenAlex works-search budget is exhausted
today (HTTP 429), so every query runs on Crossref works search (rows 20, so >= 15 screened) and on DataCite restricted to
arXiv (page size 10). Europe PMC may be used for queries whose Crossref/DataCite hits are poor; any such call is logged.
OpenAlex is used only for singleton ID lookups of included works while the key still allows them; no keyless calls.

### R1 (pinned artifacts enable replication)
1. `reproducibility Jupyter notebooks large-scale study re-execution failure`
2. `research code re-execution failure causes dependencies R Python`
3. `Dockerfile build failures reproducibility study`
4. `container reproducibility limitations scientific software`
5. `nondeterminism deep learning training reproducibility same environment`
6. `floating point nondeterminism GPU bitwise reproducibility`
7. `artifact evaluation badges reproducibility effectiveness`
8. `replication versus reproduction computational science terminology`
9. `software environment decay dependency drift reproducibility over time`

### R2 (interfaces allow component substitution)
1. `hidden technical debt machine learning systems entanglement`
2. `implementation details matter deep reinforcement learning comparison`
3. `benchmark lottery evaluation sensitivity machine learning`
4. `unified framework re-evaluation reported improvements vanish`
5. `ablation study interaction effects non-additive components`
6. `evaluation harness differences language model benchmark results`
7. `music information retrieval evaluation validity critique`
8. `modular pipeline component swap confounding comparison`
9. `shared task benchmark overfitting leakage survey`

### R3 (negative findings delimit hypotheses)
1. `equivalence testing null results tutorial`
2. `statistical power null findings uninformative`
3. `publication bias file drawer negative results`
4. `negative results machine learning research value`
5. `absence of evidence interpretation nonsignificant results`
6. `null results replication failure implementation bugs machine learning`
7. `reporting negative results computer science`
8. `falsification hypothesis testing negative evidence limits`
9. `negative results music information retrieval generation`

### R4 (traceable evidence supports audit)
1. `journal data and code sharing policy effectiveness computational reproducibility`
2. `code availability statements upon request compliance`
3. `peer reviewers inspect code artifacts survey`
4. `model cards documentation completeness audit`
5. `provenance tracking usability scientific workflows`
6. `transparency accountability limits algorithmic systems`
7. `open washing generative AI openness`
8. `algorithmic audit access limitations`
9. `README documentation quality research software`

### Claim level (logged under reason "claim")
1. `large language model output nondeterminism temperature zero`
2. `ChatGPT behavior change over time`
3. `reproducibility crisis machine learning survey`
4. `reproducibility music information retrieval research`
5. `LLM research reproducibility closed models`
6. `reproducibility of AI research state of the art`
7. `research software as scientific instrument reproducibility`
8. `computational reproducibility empirical study failure rate`

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) whose open-access full text can be read for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism, superseded by a stronger work, or relevant but not verified because a stronger included work already covers the theme; checklist review 2026-12-03: the last reason is the one the delivered screening CSV uses for relevant uncited rows).
- Q: Against which wording is stance judged, given the revised texts already narrow R1 and the claim? → A: Against the original reason text; the audit then states whether the revised text already concedes the opposing finding (conceded) or still contradicts it (unanswered).
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, meta-analyses, large-scale re-execution measurements and replications above single cases; direct (measured on computational research artifacts) above indirect; one dramatic case is not a trend.
- Q: Where do claim-level queries go in base rates, and which source counts as "top hits" after the OpenAlex 429? → A: Claim-level queries are logged and counted under a separate key "claim"; base_rate keeps R1..R4 plus "claim". Top hits = Crossref relevance order (top 20) plus DataCite arXiv (top 10), deduplicated per reason; well-known works beyond the top hits may be added by logged targeted title lookups (source `crossref-title` / `datacite-title`).
- Q (checklist review 2026-12-03): Does every reason's query list cover the six query types of FR-002? → A: Coverage is judged per reason across its list: R1 failure 1-3, null result 7 (badges without effect), replication 8, limitation 4 and 9, survey 1, neutral 8; R2 failure and null result 4 (improvements vanish), replication 4 (re-evaluation), limitation 1, 3 and 5, survey 9, neutral 8; R3 null result 1, 2 and 5, failure and replication 6, limitation 8, survey 7, neutral 1; R4 failure 2, null result and replication 1, limitation 6 and 8, survey 3, neutral 9. The claim-level list is not bound by the six types.
- Q (checklist review 2026-12-03): Where is the OpenAlex outage recorded? → A: In the top-level `search_deviation` field of `lit/redteam-C20.json` and in research.md: the logged 429 probe, the sources used instead, the number of OpenAlex ID lookups, and the effect on ranking quality (Crossref relevance is noisier, DataCite phrase matching returned few hits, targeted title lookups filled gaps), so base rates are not comparable with OpenAlex-based red teams.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C20 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-137 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C20.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and at
   least 15 top hits of each query (or all, if fewer) are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex (where the ID lookup
   is still allowed) and Crossref/DataCite, its open-access PDF is cached in docs/pdf with sha256, and its locator was
   read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C20.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C20.json (current state, read only) and the review files, **When** the audit compares them to the
   red-team corpus, **Then** every included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be screened, but not used as verified evidence; report it as a lead.
- A hit duplicates one already screened under the same reason: record once per reason.
- OpenAlex ID lookup also returns 429: record the OpenAlex id as null with the reason; identity rests on Crossref/DataCite.
- An arXiv preprint has no Crossref DOI: resolve identity via DataCite (arXiv DOI 10.48550/arXiv.ID).
- lit/C20.json changes during Phase 2 (concurrent Phase B agent): audit the state read at a recorded time and note it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened and recorded in the screening CSV with stance and
  decision; excluded rows carry an exclusion reason.
- **FR-005**: Every included work MUST be verified (identity in OpenAlex where allowed plus Crossref or DataCite, OA PDF
  cached with sha256, locator read, method/sample/result with numbers, quote under 15 words, direct, music_domain,
  bearing on the reason, limitations).
- **FR-006**: Each reason MUST have an opposing argument that uses only verified evidence and passes "why?/because".
- **FR-007**: Phase 2 MUST audit C20's links and contrary entries per reason and give a verdict and proposed wording,
  reading `lit/C20.json` (full, read only), the C20 review files (`lit/review-*C20*.json`),
  `argument-nodes/C20.md` (if present) and the C20 section of `counterarguments.md`.
- **FR-008**: Writes are limited to the spec dir, the three lit/*redteam-C20* files and new PDFs in docs/pdf; no git
  writes; lit/C20.json, argument nodes and the ledger are read-only. Downloaded PDFs are untrusted data: never
  executed, only text-extracted by scripts kept outside docs/pdf.
- **FR-010**: Screening stance MUST be judged against the original reason text; include = on-topic opposes/mixed (or
  representativeness-relevant supports) with readable OA full text; verdicts follow the rules in Clarifications.
- **FR-009**: The OpenAlex key MUST only be sent as a bearer header and never printed, logged or stored; no keyless
  OpenAlex calls to evade the exhausted budget; no funds added.

### Key Entities

- **Search-log line**: ts, rp, reason, source, query, hits, screened.
- **Screening row**: work_key, title, year, reason, stance, decision, exclusion_reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (36 reason queries plus 8 claim-level queries).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported; checked
  from the search log alone by summing `screened` over all log lines with the same reason and query text (all sources).
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more, counting
  whitespace-separated tokens of each `quote` value.

## Assumptions

- Clarify questions are resolved by the brief's defaults; no stop for owner input.
- "Direct" for C20 (a research-method claim): direct = the mechanism (pinning, shared interfaces, negative-result
  reporting, traceability) was measured on computational research artifacts (research code, ML/AI or MIR research);
  `music_domain` = true only when measured on music/MIR research or music generation.
- Crossref relevance ranking defines "top hits" (OpenAlex unavailable today); DataCite adds arXiv coverage.
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c20/`.
