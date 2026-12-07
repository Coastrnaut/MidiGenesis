# Feature Specification: RP-147 Red team C10 (systematic opposing literature review)

**Feature Branch**: `main` (research ledger feature RP-147; shared checkout, no branch, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-147 Red team C10: systematic opposing literature review against claim C10 'Explicit offline and remote execution boundaries can reduce unnecessary network disclosure.' Blind phase from claim text, revised claim, 4 reason texts and scope.md only; negation per reason; >=8 preregistered queries per reason written into the spec before running; log every call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C10.json, review files, argument node C10, counterarguments C10 section; verdict per reason (stands/narrow/concede/drop) and proposed wording. Outputs: lit/redteam-C10.json, search-log-redteam-C10.jsonl, screening-redteam-C10.csv. No git writes."

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C10.json` fields `claim_text`, `revised_claim`, and each reason's `text` / `revised_text` (C10-R1..R4).
- `docs/lab/paper/scope.md`.

Claim (original): "Explicit offline and remote execution boundaries can reduce unnecessary network disclosure."
The revised claim already concedes: reduction is by design (fewer requests, smaller payloads, fewer destinations, less
retained text), not measured for MidiGenesis; no privacy guarantee; after consent the plan goes to the accepted
provider under its retention, so the reduction is chiefly to non-provider parties and on declined or offline runs.

Reason texts (original / revised, abbreviated):
- **C10-R1**: offline generation needs no provider request / locally processed work sends no data to a remote
  operator, while network-centric designs give the operator access to and control over client data.
- **C10-R2**: data minimization bounds payload scope / minimization limits what a recipient can learn; free text to an
  LLM can carry inferable personal information; an LLM-judged analysis of ShareGPT prompts found unneeded details in
  about a quarter.
- **C10-R3**: allowlisting narrows destinations / default-deny (allowlisted) destinations and data-flow policies block
  exfiltration paths that LLM-integrated applications otherwise expose.
- **C10-R4**: transcript controls limit retained sensitive artifacts / LLM transcripts often contain personal and
  sensitive material, so a retained store holds such text; opt-in retention avoids creating that store by default.

## Negations (blind, written before any search)

- **N1 (against R1)**: "Offline/local" does not mean "no disclosure": local and on-device software still discloses
  through telemetry, third-party libraries, update and model-download checks, crash reporting, and settings that do
  not do what they say; locally hosted LLM servers are themselves often exposed to the network; and local models are
  weaker, so users and developers route work to cloud services anyway (the boundary is bypassed in practice).
  Evidence: measurement studies of apps transmitting despite opt-out/offline settings or privacy labels; scans of
  exposed self-hosted LLM endpoints; on-device model leakage/extraction; usage studies showing privacy-utility
  trade-offs push users to remote services.
- **N2 (against R2)**: Minimizing payload fields does not bound what a recipient learns: LLMs infer personal
  attributes from innocuous text, redaction/PII scrubbing is incomplete and re-identification succeeds on residuals,
  metadata and timing leak, and data minimization in ML is hard to operationalize and gives no formal privacy.
  Evidence: attribute-inference studies, sanitization/redaction failure rates, re-identification studies, analyses of
  the data-minimization principle showing weak privacy gains or utility costs.
- **N3 (against R3)**: Allowlists do not reliably narrow destinations: allowlisted hosts with open redirects, JSONP or
  user-content endpoints let data escape (CSP allowlist bypass), prompt injection exfiltrates through allowed
  channels (rendered markdown, permitted tools), egress filtering is evaded by covert/DNS channels, and LLM-app
  defences fall to adaptive attacks. Evidence: large-scale CSP bypass measurements, prompt-injection exfiltration
  studies against defended agents, defence-evaluation surveys showing high residual attack success.
- **N4 (against R4)**: Opt-in transcript controls do not limit retained sensitive artifacts: defaults and consent
  interfaces are manipulated or ignored (users accept), data persists after deletion (backups, flash remanence,
  caches, logs, provider-side retention), more user control can increase disclosure (control paradox), and not
  retaining transcripts harms auditability and accountability. Evidence: consent/dark-pattern measurements,
  deletion/remanence studies, privacy-control paradox experiments, logging/audit-need studies for LLM agents.
- **Claim level**: Explicit boundaries create a false sense of privacy and consent fatigue; disclosure is dominated by
  the accepted provider (so the boundary changes little when cloud is used), and privacy notices/consent rarely change
  behaviour. Evidence: notice-and-consent failure studies, privacy-paradox meta-analyses, LLM-user disclosure studies.

## Preregistered queries (fixed before the first search call)

Sources: OpenAlex works search (covers arXiv; per-page 10, pages 1-2, so 20 hits screened per query), Crossref works
search for queries marked (X) (rows 15, logged as a separate call; screening deduplicated per reason).

### R1 (offline/local processing avoids provider disclosure)
1. `mobile apps send data despite opt-out privacy settings measurement` (X)
2. `privacy labels inaccurate data collection app store analysis`
3. `third-party library tracking telemetry desktop software measurement`
4. `exposed self-hosted large language model servers internet scan`
5. `on-device machine learning model privacy leakage extraction`
6. `local large language model versus cloud privacy utility trade-off`
7. `edge computing privacy limitations survey` (X)
8. `offline mode applications network traffic analysis`
9. `client-side processing privacy failure null result`

### R2 (data minimization bounds payload scope)
1. `large language models infer personal attributes from text` (X)
2. `data minimization principle machine learning privacy`
3. `PII redaction sanitization failure re-identification text`
4. `text anonymization evaluation residual disclosure risk`
5. `privacy-preserving prompts LLM sanitization utility loss`
6. `metadata leakage encrypted traffic inference`
7. `operationalizing data minimization GDPR limitations` (X)
8. `user prompts personal information disclosure chatbot conversations`
9. `data minimization replication empirical evaluation`

### R3 (allowlisting narrows destinations)
1. `content security policy whitelist bypass large-scale study` (X)
2. `prompt injection data exfiltration LLM agents`
3. `prompt injection defenses adaptive attacks evaluation`
4. `egress filtering evasion DNS covert channel exfiltration`
5. `open redirect vulnerabilities measurement`
6. `information flow control LLM agents security policy`
7. `allowlist security effectiveness limitations` (X)
8. `LLM-integrated application security survey`
9. `sandboxing LLM tools network isolation failure`

### R4 (transcript controls limit retained artifacts)
1. `privacy paradox control more disclosure experiment` (X)
2. `cookie consent dark patterns measurement compliance`
3. `secure deletion flash storage data remanence`
4. `default settings opt-in opt-out privacy behaviour`
5. `chatbot conversation logs privacy retention users`
6. `logging audit trails LLM agents accountability`
7. `right to be forgotten deletion compliance study` (X)
8. `users sharing sensitive information with conversational agents`
9. `data retention policies effectiveness null result`

### Claim level (logged under reason "claim")
1. `notice and consent privacy failure empirical` (X)
2. `privacy paradox meta-analysis`
3. `privacy by design effectiveness evaluation`
4. `privacy settings false sense of security users`
5. `LLM chatbot users privacy concerns disclosure study`
6. `consent fatigue privacy decisions`
7. `privacy-enhancing technology adoption limitations survey`
8. `network disclosure reduction measurement application privacy`

## Clarifications

### Session 2026-12-03

Resolved autonomously with defaults from the red-team brief (no owner stop).

- Q: Which screened works get decision "include"? → A: On-topic works with stance opposes or mixed (and supports works needed to judge representativeness) whose open-access full text can be read for verification; all others are "exclude" with a reason (off-topic, no OA full text, duplicate, not about the mechanism, superseded by a stronger work).
- Q: Against which wording is stance judged, given the revised texts already concede "by design, no guarantee"? → A: Against the original reason text; the audit then states whether the revised text already concedes the opposing finding (conceded) or still contradicts it (unanswered).
- Q: What decides a verdict? → A: stands = every verified opposing work is answered by equal-or-stronger direct evidence; narrow = the reason holds only in a stated sub-scope; concede = it holds but must state a named contrary finding; drop = verified opposing evidence outweighs support or support is indirect only.
- Q: How is "strongest" opposing evidence ranked? → A: Surveys, meta-analyses, large-scale measurements and replications above single cases; direct (tested in LLM agents/applications) above indirect; one dramatic case is not a trend.
- Q: Where do claim-level queries go in base rates? → A: Logged and counted under a separate key "claim"; base_rate keeps R1..R4 plus "claim".

### Checklist review 2026-12-03

- Q: What do the stance values mean? → A: Judged against the original reason text: opposes = the work's result, if
  true, contradicts the reason; supports = it bears the reason out; mixed = it supports one part or setting and
  contradicts another, or reports both; irrelevant = it does not test the reason's mechanism. Irrelevant rows count in
  `screened` only.
- Q: Which query types does each reason cover (FR-002)? → A: The types are required across each reason's 9 queries,
  not one per query. Coverage as preregistered: R1 failure, null result, limitation/survey and neutral terms, no
  replication term; R2 replication, failure, limitation and neutral terms, no null-result or survey term; R3 failure,
  evaluation, limitation, survey and neutral terms, no null-result or replication term; R4 null result,
  effectiveness and neutral terms, no failure, survey or replication term. The missing types are a limitation of the
  preregistration, recorded here; queries were not added after searching began.
- Q: OpenAlex refused the first call (HTTP 429, daily key budget). What defines "top hits"? → A: The preregistered
  queries were run unchanged on Crossref (rows 20) and DataCite arXiv (page size 10); top hits are the first results of
  each source in its default relevance order, and a source returning fewer than 15 (including 0) is screened in full
  with its count logged. No keyless OpenAlex fallback was used. OpenAlex was used afterwards only for identity lookups
  by ID once it answered. The deviation is recorded in `search_deviation` in `redteam-C10.json`.
- Q: How are lookups outside the screened top hits logged? → A: Identity and targeted title lookups are logged as
  search-log lines with their own source tag (`openalex-id`, `crossref-title`, `datacite-title`, or `openalex-title`
  per research.md), `screened` 1, and the reason they serve.
- Q: How are the success criteria checked? → A: SC-001 from the query lists in this spec and the search log; SC-002 to
  SC-005 from the three output files. A quote word is a whitespace-separated token. Merges of red-team evidence into
  `lit/C10.json` (`merged_from: "redteam-RP-147"`) are done by the C10 evidence features and the lead, not by this
  feature (FR-008).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case per reason (Priority: P1)

The paper lead needs, for each C10 reason, the strongest evidence-based argument for its negation, built without seeing
the paper's chosen sources, so that the argument feature RP-127 must answer real opposition.

**Why this priority**: Without it the claim rests on possibly cherry-picked sources.

**Independent Test**: `redteam-C10.json` lists, per reason, a negation, an opposing argument and verified evidence
entries (identity, sha256, locator, quote < 15 words, method/result with numbers, direct, music_domain).

**Acceptance Scenarios**:

1. **Given** the preregistered queries, **When** the search runs, **Then** every call is logged with hit counts and at
   least 15 top hits of each query are screened with stance and decision.
2. **Given** an included work, **When** it is verified, **Then** its identity resolves in OpenAlex and Crossref/DataCite,
   its open-access PDF is cached in docs/pdf with sha256, and its locator was read.

### User Story 2 - Audit of the paper's selection (Priority: P1)

After unblinding, the lead needs per-reason findings on missed contrary works, cherry-picked or overstated links,
directness disputes, base rate, and a verdict with proposed wording.

**Independent Test**: each reason object in `redteam-C10.json` has a filled `audit`, `verdict` in
{stands, narrow, concede, drop}, `proposed_wording` and `must_answer`.

**Acceptance Scenarios**:

1. **Given** lit/C10.json and the review files, **When** the audit compares them to the red-team corpus, **Then** every
   included opposing work is either reported as missed or noted as already answered.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead needs one claim verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: top-level `claim_verdict`, `strongest_counterargument`, `proposed_claim_wording` are non-empty.

### Edge Cases

- A query returns fewer than 15 hits: screen all and log the count.
- An included work has no open-access PDF: it may be screened, but not used as verified evidence; report it as a lead.
- A hit duplicates one already screened under the same reason: record once per reason.
- Crossref/OpenAlex disagree on metadata: record OpenAlex id and Crossref DOI, prefer the version of record.
- An arXiv preprint has no Crossref DOI: resolve identity via DataCite (arXiv DOI 10.48550/arXiv.ID).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Phase 1 MUST use only the blind inputs listed above until the opposing case is drafted.
- **FR-002**: The spec MUST hold >= 8 preregistered queries per reason, including failure, null-result, replication,
  limitation, survey and neutral terms, written before any search call.
- **FR-003**: Every search call MUST be logged as one JSON line `{ts, rp, reason, source, query, hits, screened}`,
  including refused calls (with the HTTP status in a note) and identity or targeted lookups.
- **FR-004**: At least the top 15 hits of each query MUST be screened and recorded in the screening CSV with stance and
  decision; excluded rows carry an exclusion reason.
- **FR-005**: Every included work MUST be verified (identity in OpenAlex plus Crossref or DataCite, OA PDF cached with
  sha256, locator read, method/sample/result with numbers, quote under 15 words, direct, music_domain).
- **FR-006**: Each reason MUST have an opposing argument that uses only verified evidence and passes "why?/because".
- **FR-007**: Phase 2 MUST audit C10's links and contrary entries per reason and give a verdict and proposed wording.
- **FR-008**: Writes are limited to the spec dir, the three lit/*redteam-C10* files and new PDFs in docs/pdf; no git
  writes; lit/C10.json, argument nodes and the ledger are read-only.
- **FR-009**: The OpenAlex key MUST only be sent as a bearer header and never printed, logged or stored.

### Key Entities

- **Search-log line**: ts, rp, reason, source, query, hits, screened.
- **Screening row**: work_key, title, year, reason, stance, decision, exclusion_reason.
- **Evidence entry**: verified work with identity, cache hash, locator, method, finding, quote, direct, music_domain,
  bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict,
  proposed wording, must_answer.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: >= 8 queries per reason preregistered and run (>= 32 queries, plus claim-level queries).
- **SC-002**: >= 15 hits screened per query (or all hits when fewer), with stance counts per reason reported.
- **SC-003**: Each reason has >= 2 verified opposing or mixed evidence entries with sha256, or an explicit statement that
  none was found.
- **SC-004**: Every reason has a verdict from the fixed set and proposed wording; the claim has a verdict and a single
  strongest counterargument.
- **SC-005**: All three output files parse (JSON / JSONL / CSV) and contain no quote of 15 words or more.

## Assumptions

- Clarify questions are resolved by the brief's defaults; no stop for owner input.
- "Direct" follows the paper convention: for agent, tool, privacy, provider and budget mechanisms, direct = tested in
  LLM agents or applications; for music claims, direct = measured on symbolic music or music generation.
- OpenAlex relevance ranking defines "top hits"; Crossref is a secondary source for selected queries.
- Base rates count each screened work once per reason; irrelevant hits count in `screened` only.
- Scratch work lives in the session scratchpad `redteam-c10/`.
