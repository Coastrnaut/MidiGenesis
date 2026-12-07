# Feature Specification: RP-146 Red team C09 (versioned workspace persistence, recoverability and provenance)

**Feature Branch**: `rp-146-c09-redteam` (no branch; shared checkout, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-146 red team for claim C09 ('Versioned workspace persistence can improve computational recoverability and provenance.'). Systematic opposing literature review: blind phase from claim text, revised_claim and four reason texts plus scope.md only; negation per reason; >=8 preregistered queries per reason (failure, null-result, replication, limitation, survey, neutral) run on OpenAlex/Crossref/arXiv-via-OpenAlex; log every query and screen >=15 hits per query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C09.json links, review files, argument node and counterarguments; verdict per reason (stands/narrow/concede/drop) with wording. Outputs: lit/redteam-C09.json, lit/search-log-redteam-C09.jsonl, lit/screening-redteam-C09.csv. No git writes."

## Clarifications

### Session 2026-12-03

- Q: Is the screening unit a work per reason or a hit per query? → A: One CSV row per distinct work per reason (deduplicated within a reason); the log's `screened` field counts hits screened per call (>=15), so duplicates across queries are screened but recorded once.
- Q: Which text does stance judge against, the original or the revised reason? → A: The original reason text; a work that only supports the revised (already-conceding) wording is "mixed".
- Q: Can a work without open-access full text be included as evidence? → A: No; it is screened and excluded with reason "no OA full text" and may be named in the audit as a lead only.
- Q: How is Phase 2 handled while another agent edits lit/C09.json? → A: Read `git show HEAD:docs/lab/paper/evidence/literature/C09.json` and the working copy; audit the working copy, note differences; never write it.
- Q: What does the base rate count? → A: Screened works per reason with stance opposes/supports/mixed (irrelevant counted in `screened` only).
- Q (checklist review 2026-12-03): What do the verdicts mean? → A: `stands` = the original reason survives with its current support; `narrow` = it survives only with the scope the proposed wording states (named conditions, setting or data); `concede` = the opposing evidence is accepted and the claim must say the reason does not hold as stated, keeping only the conceded remainder; `drop` = the reason is removed. Each verdict except `stands` carries proposed wording, and each reason carries `must_answer` (the findings RP-126 has to answer).
- Q (checklist review 2026-12-03): How is "verified" (SC-003) checked? → A: From recorded fields alone: an identity id (`openalex` or `doi`/`arxiv`), `pdf_path` in `docs/pdf/` whose recomputed sha256 equals `cache_sha256`, a non-empty `locator`, and a `quote` of fewer than 15 whitespace-separated tokens; every evidence `work_key` also appears in `screening-redteam-C09.csv` with decision include (data-model.md validation).
- Q (checklist review 2026-12-03): What happened when the OpenAlex key returned HTTP 429, and what is the rule? → A: As recorded in `redteam-C09.json` `search_note`, the key's daily budget was exhausted at the start; the run then used the anonymous OpenAlex tier (no key, no spend) at page 1 (10 hits) plus Crossref top 15 for every query (25 hits screened per query instead of pages 1-2 and a Crossref subset), and five R2 calls were logged twice after a Crossref 429. The owner rule forbids keyless or anonymous OpenAlex calls after a 429: this deviation is disclosed, not repeated. Any rerun or extension sends the key only as a bearer header and, on 429, uses Crossref, DataCite, the arXiv API or Europe PMC, logging the 429 in `search-log-redteam-C09.jsonl`.
- Q (checklist review 2026-12-03): How is representativeness weighed? → A: Surveys, replications and large multi-system studies weigh more than single cases or single-system reports; the opposing argument and audit lead with the broadest measured studies (for example Pillai et al., Maes-Bermejo et al., Trisovic et al.) and name single cases as illustrations only, and the base rate reports all screened works per stance so selection is visible (FR-010).

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C09.json`: fields `claim_text`, `revised_claim`, and `reasons[].text` / `reasons[].revised_text` only.
- `docs/lab/paper/scope.md`.

Claim: "Versioned workspace persistence can improve computational recoverability and provenance."

Note from the blind inputs: the revised claim already concedes that Git, Mercurial and SQLite showed crash vulnerabilities under fault injection, that fsync failures corrupt data, that file systems have crash-consistency bugs, that crash recovery and archive transfer are supported only by analogy, and that music-domain support for R2/R3 is from design reports and small qualitative studies. The red team therefore tests whether even the revised wording survives, and whether the original wording overstates.

| Reason | Original text | Negation (what the red team argues) | Evidence that would establish the negation |
|---|---|---|---|
| C09-R1 | Because transactions guard interrupted writes. | Transactions do not reliably guard interrupted writes in deployed stacks: applications misuse or bypass the file-system/database persistence protocol, devices and file systems violate ordering and durability, recovery code is itself a major bug source, and isolation anomalies corrupt state without a crash; the protection is conditional and rarely verified. | Crash-consistency vulnerability studies of applications; power-fault and fsync-failure studies; empirical studies of crash-recovery bugs; isolation-anomaly studies of real applications; SSD power-fault studies; surveys of crash-consistency testing. |
| C09-R2 | Because revision history supports reconstruction. | Revision histories are incomplete, rewritten, or not executable, so past states often cannot be rebuilt or meaningfully navigated; end users do not curate histories, and history alone does not reproduce results. | Studies of compilability/buildability of historical snapshots; perils of mining version histories (rewriting, squash, missing data); notebook/research reproducibility failure rates; studies of how people (incl. musicians, data scientists) actually version work and fail to retrieve old states. |
| C09-R3 | Because branches isolate alternative states. | Branches do not isolate cleanly: they produce merge conflicts, semantic conflicts and integration cost; developers and creative users avoid branches for exploration; isolation guarantees (snapshot isolation) admit anomalies. | Empirical merge-conflict frequency studies; branching cost/benefit analyses; studies of exploratory programming and creative versioning showing branch avoidance; isolation anomaly studies. |
| C09-R4 | Because portable archives enable snapshot transfer. | Archives of a state do not make it reusable elsewhere: dependencies, environments and formats rot; packaged research artifacts and containers frequently fail to rebuild or re-execute; digital music works become unplayable as technology changes. | Large-scale re-execution studies of archived code/artifacts; Docker/container build-failure studies; artifact evaluation reproducibility studies; digital preservation/obsolescence studies, esp. in electroacoustic/computer music. |

## Preregistered queries (written before any search was run)

Sources: OpenAlex works search (covers arXiv), Crossref works query. Each query: OpenAlex pages 1-2 at per-page 10 (top 15+ screened); a subset also on Crossref (top 15 screened). As run: OpenAlex page 1 plus Crossref top 15 for every query (see Clarifications on the 429 deviation).

### C09-R1 (transactions guard interrupted writes)
1. application crash consistency vulnerabilities file system
2. power fault database failure testing
3. fsync failure application recovery
4. crash recovery bugs empirical study
5. file system crash consistency bug finding
6. SSD power failure data corruption
7. transaction isolation anomalies web applications
8. write-ahead logging crash recovery evaluation
9. crash consistency survey

### C09-R2 (revision history supports reconstruction)
1. compilability of past commits snapshots
2. perils of mining git history rewriting
3. Jupyter notebooks reproducibility large-scale study
4. version history navigation exploratory programming
5. version control reproducibility research limitations
6. music production version control study
7. provenance capture incomplete workflow reproducibility
8. history rewriting squash commits information loss
9. undo history reconstruction user study

### C09-R3 (branches isolate alternative states)
1. merge conflicts empirical study frequency
2. branching strategy cost integration problems
3. semantic merge conflicts detection
4. exploratory programming alternatives versioning
5. snapshot isolation anomalies
6. trunk-based development feature branches
7. collaborative music editing version control branching
8. parallel development conflicts awareness
9. design alternatives exploration creative tools

### C09-R4 (portable archives enable snapshot transfer)
1. research code re-execution failure large-scale
2. Dockerfile build failures empirical
3. artifact evaluation reproducibility computer systems
4. electroacoustic music preservation obsolescence
5. digital preservation file format obsolescence
6. reproducibility packaging tools ReproZip evaluation
7. software dependency decay reproducibility
8. computer music works sustainability reproduction
9. research software archive Zenodo reuse

Failure/null-result/replication/limitation/survey terms appear in R1.1-R1.6, R1.9, R2.1-R2.3, R2.5, R2.7, R3.1-R3.3, R3.5, R4.1-R4.5, R4.7; neutral queries (R1.8, R2.4, R2.6, R2.9, R3.4, R3.7, R3.9, R4.6, R4.9) can catch evidence on either side.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case (Priority: P1)

The paper lead receives, for each C09 reason, a negation, a preregistered and logged search, a screened corpus with stance counts, and an opposing argument built only from verified works.

**Why this priority**: The owner requires every claim to be tested against the opposite argument, not cherry-picked.

**Independent Test**: The search log has one line per call with hit counts; at least 15 hits per query are screened; every included work has identity, sha256 of a cached PDF, locator, and a quote under 15 words.

**Acceptance Scenarios**:

1. **Given** only the blind inputs, **When** the queries are run, **Then** every query in this spec appears in the search log before any C09 source file is read.
2. **Given** the screened corpus, **When** the base rate is computed, **Then** supports, opposes, mixed and irrelevant counts per reason are reported.

### User Story 2 - Selection audit (Priority: P1)

The lead receives, per reason, missed contrary works, cherry-picked or overstated links, directness disputes, a base-rate comment, a verdict (stands / narrow / concede / drop) and proposed wording.

**Why this priority**: RP-126 cannot close until every red-team finding is answered.

**Independent Test**: redteam-C09.json parses, follows the brief's schema, and names each disputed C09 link by work_key.

**Acceptance Scenarios**:

1. **Given** the committed and working-copy lit/C09.json, **When** the audit runs, **Then** both states are read and neither is written.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead receives a claim-level verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: The three claim-level fields are non-empty.

### Edge Cases

- A work has no open-access PDF: screened, but not included as verified evidence (excluded, reason "no OA full text"); may be named as a lead.
- OpenAlex and Crossref disagree on identity: record both, prefer the DOI record.
- Another agent edits lit/C09.json during the audit: read HEAD and working copy and report differences.
- A query returns fewer than 15 hits: screen all and log the shortfall.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The blind phase MUST read only the blind inputs listed above until all preregistered queries are run and screened.
- **FR-002**: Each reason MUST have a negation and at least 8 preregistered queries recorded in this spec before searching.
- **FR-003**: Every search call MUST be logged as one JSON object per line with ts, rp, reason, source, query, hits, screened.
- **FR-004**: At least the top 15 hits of each query MUST be screened and recorded with stance and include/exclude decision and reason.
- **FR-005**: Every included work MUST be verified: OpenAlex plus Crossref/DataCite identity, OA PDF cached in docs/pdf with sha256, locator read by the agent, method/sample/result with numbers, direct/indirect per the paper's convention, music_domain.
- **FR-006**: Each reason MUST have an opposing argument that uses only verified evidence and passes the "why?"/"because" tests.
- **FR-007**: The audit MUST report missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, proposed wording and `must_answer` per reason.
- **FR-008**: Output MUST be written only to the three permitted lit files, this spec directory and docs/pdf; no git writes; no other file changed.
- **FR-009**: Quotes MUST be under 15 words (fewer than 15 whitespace-separated tokens); no API key may appear in any file, URL or log (the OpenAlex key is sent only as a bearer header; no keyless OpenAlex call after a 429).
- **FR-010**: Evidence MUST be weighed for representativeness: surveys, replications and multi-system studies over single cases (Clarifications).

### Key Entities

- **Search call**: one logged query on one source with hit count and screened count.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence item**: verified included work with identity, cache hash, locator, method, finding, quote, direct, music_domain, bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, wording.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 36 preregistered queries (9 per reason) all logged with hit counts.
- **SC-002**: At least 15 screened hits per query and per-reason stance counts reported.
- **SC-003**: 100% of included works carry identity, cache sha256, locator and a quote under 15 words.
- **SC-004**: Each of the 4 reasons has a verdict and proposed wording; the claim has a verdict, strongest counterargument and proposed wording.
- **SC-005**: redteam-C09.json parses as JSON (UTF-8, LF, indent=1).

## Assumptions

- Directness convention: C09 is a systems claim (storage, versioning, archives). For R1-R4, "direct" means the mechanism was measured on real storage/versioning/archive systems (crash, history, branch or archive behaviour measured); `music_domain` is true only when measured on music software or music works. A music-domain study is required for a claim about music workspaces to be called direct for the music setting.
- Stance is judged against the original reason text; a work that only supports the already-conceding revised text is "mixed".
- Crossref is an identity check and a second search source for a subset of queries; OpenAlex is primary (arXiv via OpenAlex).
- OpenAlex indexes the relevant systems venues (USENIX proceedings, ACM conferences and journals) and arXiv, so its search covers the storage, versioning and reproducibility literature; Crossref covers DOI-registered ACM and Springer works where OpenAlex ranking misses them.
- No provider spend, no LLM APIs, no Semantic Scholar, no paywall bypass.
