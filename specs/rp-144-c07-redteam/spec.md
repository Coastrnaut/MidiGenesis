# Feature Specification: RP-144 Red team C07 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-144; no branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-144 Red team C07: systematic opposing literature review against 'Revision-aware edit contracts can preserve accepted composition state under conflicting proposals.' Blind phase from claim and four reason texts only; negation per reason; preregister >=8 queries per reason; log every query; screen top 15+ hits per query; verify included works; build strongest opposing case per reason. Unblinded phase: audit C07 selection, verdict per reason stands/narrow/concede/drop with proposed wording. Outputs docs/lab/paper/evidence/literature/redteam-C07.json, search-log-redteam-C07.jsonl, screening-redteam-C07.csv."

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) that have open-access full text for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism).
- Q: Do Crossref runs of the same query count separately toward screening? → A: Yes; each (source, query) call is logged and its top hits screened; a work already screened under the same reason is recorded once per reason.
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or the reason adds nothing beyond another reason.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, multi-system bug/anomaly studies and replications above single cases; direct (mechanism tested in deployed applications or LLM agents) above indirect; music-domain evidence is noted separately.
- Q: Is a general database or file-system study "direct" for R1-R4? → A: Direct only when it tests the same mechanism (revision validation, atomic commit, locks, abort/rollback) in real applications or LLM agents; theory or textbook mechanism descriptions are indirect; music_domain is true only for symbolic music editing or generation.

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C07.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C07-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Revision-aware edit contracts can preserve accepted composition state under conflicting proposals."
The revised claim (claim-level wording) narrows to stale or protected-scope proposals, names a
protection-versus-completion tradeoff and says direct music-domain evidence is narrow.

Reason texts (original / revised, abbreviated):
- **C07-R1**: revision checks detect stale edits / commit-time validation against the base state detects proposals
  invalidated by intervening commits (lost updates), only at the checked granularity.
- **C07-R2**: atomic commit avoids partial changes / when correctly implemented on the actual storage stack.
- **C07-R3**: track locks constrain edits / hierarchical locks prevent other actors modifying a locked unit; granularity
  sets the protection-versus-permitted-edits tradeoff.
- **C07-R4**: rejection preserves previous state / a refused proposal is never applied (deferred update, intentions
  list, shadow version), so previously accepted state is unchanged; a consequence of R1/R2.

## Negations (blind, written before any search)

- **N1 (against R1)**: Base-revision checks do not reliably detect the staleness that matters. Version or timestamp
  validation catches only write-write conflicts at the checked granularity; read-write dependencies (write skew under
  snapshot isolation), semantic or indirect conflicts and intention violations pass the check; under contention
  optimistic validation turns into high abort rates and starvation, so detection buys little useful work. Evidence
  that would establish it: isolation-anomaly studies in real applications, semantic-merge-conflict studies showing
  textual/version checks miss conflicts, OCC-versus-locking performance evaluations under contention, collaborative
  editing studies where convergence or version checks fail to preserve user intention, and LLM-agent studies where
  agents act on stale context despite checks.
- **N2 (against R2)**: Atomic commit as deployed frequently does not avoid partial changes. File systems and
  applications have crash-consistency bugs (non-atomic rename/update protocols, fsync misuse), databases advertising
  ACID violate it under testing, and application code misuses transactions. Evidence: crash-consistency bug studies,
  ACID/isolation testing results on production databases, transaction-misuse studies in web/ORM applications,
  atomicity-violation bug studies, and LLM-agent tool actions that cannot be rolled back.
- **N3 (against R3)**: Locks do not usefully constrain edits in collaborative settings. Pessimistic locking hurts
  collaboration and is disliked or bypassed in groupware; coarse locks block valid work and fine locks cost overhead
  and deadlocks; LLM agents violate stated constraints and permissions, so a lock that is a prompt-level instruction
  does not hold. Evidence: groupware/real-time editor user studies comparing locking with optimistic approaches, lock
  granularity and deadlock studies, instruction-following and guardrail-violation measurements for LLM agents, music
  collaboration studies.
- **N4 (against R4)**: Rejection does not preserve state in practice or preserves it at unacceptable cost. Side
  effects escape the transaction (irreversible tool actions, external writes), recovery code is itself buggy, aborts
  waste work and cause retry storms, and rejected AI proposals are a large share of output (low acceptance rates), so
  "preserving" state can mean losing most of the work. Evidence: recovery-bug studies, rollback/undo studies of LLM
  agents, abort/wasted-work measurements, AI suggestion acceptance studies, data-loss studies in version control.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv) with per-page 10 and two pages (20 hits screened); queries marked (X)
are also run on Crossref (top 15 screened).

### R1 (revision checks detect stale edits)
1. `optimistic concurrency control high contention abort rate` (X)
2. `snapshot isolation write skew anomalies`
3. `semantic merge conflicts not detected by version control` (X)
4. `intention preservation collaborative editing lost update`
5. `isolation anomalies database-backed applications empirical study`
6. `LLM agent stale context concurrent edits`
7. `operational transformation correctness counterexamples`
8. `optimistic versus pessimistic concurrency control performance evaluation`
9. `survey concurrency control conflict detection limitations`

### R2 (atomic commit avoids partial changes)
1. `crash consistency bugs applications file systems` (X)
2. `all file systems are not created equal crash-consistent applications`
3. `ACID violations database isolation testing`
4. `fsync failure durability data loss`
5. `atomic rename crash vulnerability`
6. `transaction misuse web applications ORM empirical study` (X)
7. `atomicity violation bugs empirical study`
8. `crash recovery testing replication study`
9. `LLM agent transactional rollback tool calls`

### R3 (track locks constrain edits)
1. `locking collaborative editing user study` (X)
2. `floor control locking groupware usability`
3. `lock granularity performance contention evaluation`
4. `deadlock bugs empirical study`
5. `LLM agents violate constraints instruction following failure`
6. `LLM agent permission guardrail bypass tool use`
7. `pessimistic locking versus optimistic replication real-time collaborative editing`
8. `collaborative music editing conflicts` (X)
9. `multi-granularity locking hierarchical evaluation`

### R4 (rejection preserves previous state)
1. `rollback irreversible side effects LLM agent actions`
2. `LLM agent undo checkpoint recovery` (X)
3. `abort wasted work transactions contention`
4. `recovery bugs distributed systems study`
5. `shadow paging versus write-ahead logging performance`
6. `acceptance rate AI code suggestions rejected`
7. `user rejection AI suggestions co-creative system study`
8. `data loss version control study` (X)
9. `deferred update recovery evaluation`

### Deviation (recorded during the run, queries unchanged)

After the 18 R1/R2 OpenAlex calls the shared OpenAlex key hit its daily budget (HTTP 429, resets at midnight UTC).
The query texts are unchanged; the 18 R3/R4 queries were run instead on Crossref (top 15) and on DataCite restricted
to the arXiv DOI prefix 10.48550 (top 20), both allowed by the brief. Planned (X) Crossref repeats still run.
DataCite treats a multi-word query as an all-terms phrase match, so 16 of the 18 arXiv calls returned 0 hits. To
recover arXiv coverage for the LLM-agent parts of R3/R4, six supplementary DataCite calls (keyword AND form of
R3-5, R3-6, R4-1, R4-2, R4-6, R4-7; added after the 0-hit result, before screening) were run and are logged with
their exact query text: `LLM AND agent AND constraint AND violation`, `LLM AND agent AND guardrail`,
`LLM AND agent AND rollback`, `agent AND undo`, `code AND suggestions AND acceptance`,
`co-creative AND AI AND suggestions`. They are flagged as non-preregistered in the base rate.

### Checklist review 2026-12-03

Recorded while closing the feature; these align the spec with what was run and do not change the output.

- Q (checklist review 2026-12-03): What if OpenAlex is unavailable? → A: Per the owner rule, no keyless or anonymous
  OpenAlex call is made; the remaining preregistered queries run unchanged on Crossref (top 15) and DataCite (arXiv
  prefix 10.48550, top 20), supplementary queries are labelled non-preregistered, and the deviation is recorded in the
  spec (§Deviation) and in `redteam-C07.json` `search_deviation` (as happened: HTTP 429 after the 18 R1/R2 calls).
  FR-005 identity is then met by single-work OpenAlex DOI lookups where the budget allows (every one of the 10
  unique evidence works carries an OpenAlex ID) plus Crossref or DataCite.
- Q (checklist review 2026-12-03): Where is the key allowed? → A: Only in the `Authorization: Bearer` header of
  OpenAlex calls, read from the key file at call time; never printed, logged, written to a file or put in a URL.
- Q (checklist review 2026-12-03): How does N4 reflect R4's own admission that it is a consequence of R1/R2? → A:
  Through the `drop` rule ("the reason adds nothing beyond another reason") and the audit's independence check; N4
  itself targets what R4 adds (cost and escaped side effects). The verdict was `concede`, and the reconcile merged the
  former R4 into C07-R2.
- Q (checklist review 2026-12-03): How is SC-003 checked from the output? → A: Count, per reason, `evidence` entries
  with `bearing` opposes or mixed and a non-empty `cache_sha256`; if fewer than 2, the reason's `opposing_argument` or
  `audit` must say none was found.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C07 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-124 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C07.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and at
   least the top 15 hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C07.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C07.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be screened but not listed as verified evidence; report it as unverified.
- A hit already screened under the same reason: recorded once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and Crossref DOI, prefer the version of record.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be appended to `docs/lab/paper/evidence/literature/search-log-redteam-C07.jsonl` as
  `{"ts","rp":"RP-144","reason","source","query","hits","screened"}`.
- **FR-004**: At least the top 15 hits of each query MUST be screened into `screening-redteam-C07.csv` with columns
  `work_key,title,year,reason,stance,decision,exclusion_reason`; stance in {opposes,supports,mixed,irrelevant},
  decision in {include,exclude}; every exclude carries a reason.
- **FR-005**: Every included evidence work MUST have identity in OpenAlex (single-work lookup if search is rate-limited) plus Crossref or DataCite, an open-access PDF
  in docs/pdf with sha256, a locator read by the agent, method/sample/result with numbers, a quote under 15 words,
  `direct` and `music_domain`.
- **FR-006**: Per reason, the output MUST give base-rate counts (screened, opposes, supports, mixed).
- **FR-007**: Phase 2 MUST read lit/C07.json in full, review-round2-*.json, review-round3-C07.json if present,
  argument-nodes/C07.md and the C07 section of counterarguments.md, and report missed contrary works, cherry-picking,
  overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output `redteam-C07.json` MUST follow the brief schema, indent=1, UTF-8, LF, and parse.
- **FR-009**: The work MUST write only the spec dir, the three redteam lit files and new PDFs in docs/pdf; no git
  writes; OpenAlex key only as bearer header, never logged; no Semantic Scholar, no paywall bypass, no LLM/paid calls.

### Key Entities

- **Search call**: reason, source, query, hit count, number screened, timestamp.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 logged calls).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement
  that none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more (fewer than 15
  whitespace-separated tokens).

## Assumptions

- Documented defaults (brief): clarify questions are resolved by the brief; no stop for owner input.
- "Direct" follows the paper convention: for transaction, lock and agent mechanisms, direct = the mechanism tested in
  LLM agents or applications; for music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits are counted in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c07/`.
