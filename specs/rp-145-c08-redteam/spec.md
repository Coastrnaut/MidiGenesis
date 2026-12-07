# Feature Specification: RP-145 Red team C08 (editable symbolic outputs, roundtrip and cross-tool inspection)

**Feature Branch**: `rp-145-c08-redteam` (no branch; shared checkout, no git writes)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-145 Red team C08: systematic opposing literature review against claim C08 'Editable symbolic outputs can support deterministic roundtrip and cross-tool inspection.' Blind phase from claim text, revised claim, 4 reason texts and scope.md only; negation per reason; >=8 preregistered queries per reason; log every call; screen >=15 hits/query; verify included works; strongest opposing argument per reason. Unblind phase: audit lit/C08.json (HEAD and working copy, read only), review files, argument node C08, counterarguments C08 section; verdict per reason and proposed wording. Outputs: lit/redteam-C08.json, search-log-redteam-C08.jsonl, screening-redteam-C08.csv. No git writes."

## Clarifications

### Session 2026-12-03

- Q: Is the screening unit a work per reason or a hit per query? → A: One CSV row per distinct work per reason (deduplicated within a reason); the log's `screened` field counts hits screened per call (>=15), so duplicates across queries are screened but recorded once.
- Q: Which text does stance judge against, the original or the revised reason? → A: The original reason text; a work that only supports the revised (already-conceding) wording is "mixed".
- Q: Can a work without open-access full text be included as evidence? → A: No; it is screened and excluded with reason "no OA full text" and may be named in the audit as a lead only.
- Q: How is Phase 2 handled while another agent edits lit/C08.json? → A: Read `git show HEAD:docs/lab/paper/evidence/literature/C08.json` and the working copy; audit the working copy, note differences; never write it.
- Q: What does the base rate count? → A: Screened works per reason with stance opposes/supports/mixed (irrelevant counted in `screened` only).
- Q (checklist review): How are sources named inside the revised reason texts treated in the blind phase? → A: As hints only: they are not added to the preregistered queries and are not counted in the blind base rate; they may be looked up as labelled known-item or snowball lookups after the preregistered queries are run and screened.
- Q (checklist review): What do the verdicts mean? → A: `stands` = the original reason survives with its current support; `narrow` = it survives only with the scope the proposed wording states (named format, tool, metric or corpus); `concede` = the opposing evidence is accepted and the claim must say the reason does not hold as stated, keeping only the conceded remainder; `drop` = the reason is removed. Each verdict except `stands` carries proposed wording.
- Q (checklist review): What happens if OpenAlex is unavailable? → A: Per the owner rule, no keyless or anonymous OpenAlex call is made; every preregistered query is run on Crossref (20 rows) and DataCite instead, post-hoc and snowball queries are labelled as such in the search log, and the deviation is recorded in `redteam-C08.json` `search_deviation` (as happened: HTTP 429 daily budget). Identity is then checked against OpenAlex single-work lookups when available, otherwise Crossref or DataCite.
- Q (checklist review): Is supporting evidence reported? → A: Yes. Screened works with stance `supports` are counted in the base rate, and verified supporting works are listed in the reason's `evidence` with their bearing, so the lead can merge them as links (the RP-145 reconcile did so with `merged_from: "redteam-RP-145"`).

## Blind inputs (the only inputs read before Phase 2)

- `docs/lab/paper/evidence/literature/C08.json`: fields `claim_text`, `revised_claim`, and `reasons[].text` / `reasons[].revised_text` only.
- `docs/lab/paper/scope.md`.

Claim: "Editable symbolic outputs can support deterministic roundtrip and cross-tool inspection."

| Reason | Original text | Negation (what the red team argues) | Evidence that would establish the negation |
|---|---|---|---|
| C08-R1 | Standard MIDI events support exchange. | MIDI is a nominal but unreliable interchange format: files in the wild are noisy, toolkits parse and write the same file differently, and meta-information is missing or wrong, so "exchange" does not imply that two tools see the same music. | Dataset-quality audits of MIDI corpora (error/noise rates, missing meta-events); toolkit comparisons showing divergent parses; reports of DAW/format conversion loss; surveys listing MIDI's limitations; better alternatives (MusicXML, MEI, ABC, MGL-like text) preferred for exchange. |
| C08-R2 | Explicit timing preserves event order. | Explicit tick timing preserves at most raw onset order; quantization, tick-resolution rounding, simultaneous-event ordering, tempo-map ambiguity and tokenization (time-shift drift) change or lose timing and metrical meaning, and beat/metre recovery from MIDI fails often. | Quantization/rhythm-transcription error rates; metre/tempo estimation failure rates on MIDI; tokenization studies showing timing error or loss; studies where identical MIDI events give different musical times in different tools. |
| C08-R3 | MusicXML captures notated structure. | MusicXML captures notated structure only in principle: exporters/importers disagree, many encodings of one score exist, files are often invalid or incomplete, and notation semantics (voices, spelling, layout) are lost or altered between tools; MEI or other formats are needed. | Interoperability tests between notation programs; MusicXML dataset validity audits; MIDI-to-score conversion failure rates; studies on encoding ambiguity; MEI-vs-MusicXML comparisons. |
| C08-R4 | Canonicalization makes losses measurable. | Canonicalization does not make losses meaningfully measurable: no unique canonical form exists, normalization itself discards information, diff/edit-distance counts disagree with human judgments of severity, and metrics differ by tool, so "measured loss" is a construct-validity problem. | OMR/score-diff metric validity studies (correlation with human ratings); edit-distance metric comparisons; reports that metric choice changes rankings; canonicalization failures on malformed input. |

## Preregistered queries (written before any search was run)

Sources: OpenAlex works search (covers arXiv), Crossref works query. Each query: OpenAlex pages 1-2 (per-page 10, top 15+ screened); selected queries also on Crossref (top 15 screened). If OpenAlex is unavailable, every query runs on Crossref (20 rows) and DataCite (see Clarifications).

### C08-R1 (MIDI exchange)
1. MIDI file interoperability problems
2. MIDI dataset noise quality errors
3. Lakh MIDI dataset alignment matching errors
4. MIDI parsing library comparison discrepancies
5. symbolic music format conversion information loss
6. limitations of MIDI music representation survey
7. symbolic music toolkit MIDI processing library
8. MIDI metadata key signature time signature missing
9. standard MIDI file reproducibility symbolic music dataset

### C08-R2 (explicit timing preserves order)
1. MIDI quantization error onset
2. tempo estimation metrical level ambiguity symbolic
3. time signature estimation MIDI failure
4. beat tracking symbolic MIDI evaluation
5. MIDI tokenization time shift error accumulation
6. performance MIDI to score rhythm quantization
7. symbolic music timing representation comparison tokenization
8. MIDI tick resolution simultaneous events order
9. rhythm transcription metrical structure evaluation

### C08-R3 (MusicXML captures notation)
1. MusicXML interoperability notation software
2. MusicXML export import errors
3. MusicXML limitations music encoding
4. MEI MusicXML comparison music encoding
5. music notation format conversion loss
6. MusicXML dataset validation quality
7. MIDI to MusicXML score conversion
8. music encoding ambiguity multiple encodings same score
9. symbolic score representation survey

### C08-R4 (canonicalization makes losses measurable)
1. music score difference comparison algorithm
2. optical music recognition evaluation metric
3. music notation edit distance human judgment
4. MusicXML canonical form normalization
5. symbolic music similarity measure validity
6. score diff tool music notation
7. OMR evaluation metric correlation human ratings
8. tree edit distance music notation
9. roundtrip conversion music format evaluation

Failure/null-result/replication/limitation/survey terms appear in R1.2, R1.6, R2.1, R2.3, R2.5, R3.2, R3.3, R3.6, R4.5, R4.7; neutral queries (R1.7, R2.7, R3.9, R4.1, R4.9) can catch evidence on either side.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Blind opposing case (Priority: P1)

The paper lead receives, for each C08 reason, a negation, a preregistered and logged search, a screened corpus with stance counts, and an opposing argument built only from verified works.

**Why this priority**: The owner requires every claim to be tested against the opposite argument, not cherry-picked.

**Independent Test**: The search log has one line per call with hit counts; the screening CSV has at least 15 screened works per query; every included work has identity, sha256 of a cached PDF, locator, and a quote under 15 words.

**Acceptance Scenarios**:

1. **Given** only the blind inputs, **When** the queries are run, **Then** every query in this spec appears in the search log before any C08 source file is read.
2. **Given** the screened corpus, **When** the base rate is computed, **Then** supports, opposes, mixed and irrelevant counts per reason are reported.

### User Story 2 - Selection audit (Priority: P1)

The lead receives, per reason, missed contrary works, cherry-picked or overstated links, directness disputes, a base-rate comment, a verdict (stands / narrow / concede / drop) and proposed wording.

**Why this priority**: RP-125 cannot close until every red-team finding is answered.

**Independent Test**: redteam-C08.json parses, follows the brief's schema, and names each disputed C08 link by work_key.

**Acceptance Scenarios**:

1. **Given** the committed and working-copy lit/C08.json, **When** the audit runs, **Then** both states are read and neither is written.

### User Story 3 - Claim-level verdict (Priority: P2)

The lead receives a claim-level verdict, the single strongest counterargument and proposed claim wording.

**Independent Test**: The three claim-level fields are non-empty.

### Edge Cases

- A work has no open-access PDF: it may be screened but not included as verified evidence (recorded as excluded, reason "no OA full text").
- OpenAlex and Crossref disagree on identity: record both, prefer the DOI landing record.
- Another agent edits lit/C08.json during the audit: read both HEAD and working copy and report differences.
- A query returns fewer than 15 hits: screen all and log the shortfall.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The blind phase MUST read only the blind inputs listed above until all preregistered queries are run and screened.
- **FR-002**: Each reason MUST have a negation and at least 8 preregistered queries recorded in this spec before searching.
- **FR-003**: Every search call MUST be logged as one JSON object per line with ts, rp, reason, source, query, hits, screened.
- **FR-004**: At least the top 15 hits of each query MUST be screened and recorded with stance and include/exclude decision and reason.
- **FR-005**: Every included work MUST be verified: OpenAlex plus Crossref/DataCite identity, OA PDF cached in docs/pdf with sha256, locator read by the agent, method/sample/result with numbers, direct/indirect per the paper's convention, music_domain.
- **FR-006**: Each reason MUST have an opposing argument that uses only verified evidence and passes the "why?"/"because" tests.
- **FR-007**: The audit MUST report missed contrary works, cherry-picking, overstated links, directness disputes, base-rate comment, verdict and proposed wording per reason.
- **FR-008**: Output MUST be written only to the three permitted lit files, this spec directory and docs/pdf; no git writes; no other file changed.
- **FR-009**: Quotes MUST be under 15 words (fewer than 15 whitespace-separated tokens); no API key may appear in any file, URL or log (the OpenAlex key is sent only as a bearer header).
- **FR-010**: Supporting works found by the search MUST be reported (base-rate `supports` count and verified entries in the reason's `evidence`), not only opposing ones.

### Key Entities

- **Search call**: one logged query on one source with hit count and screened count.
- **Screened work**: work_key, title, year, reason, stance, decision, exclusion reason.
- **Evidence item**: verified included work with identity, cache hash, locator, method, finding, quote, direct, music_domain, bearing, limitations.
- **Reason audit**: missed contrary, cherry-picking, overstated links, directness disputes, base-rate comment, verdict, wording.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 36 preregistered queries (9 per reason) all logged with hit counts.
- **SC-002**: At least 15 screened works per query and per-reason stance counts reported.
- **SC-003**: 100% of included works carry identity, cache sha256, locator and a quote under 15 words.
- **SC-004**: Each of the 4 reasons has a verdict and proposed wording; the claim has a verdict, strongest counterargument and proposed wording.
- **SC-005**: redteam-C08.json parses as JSON (UTF-8, LF, indent=1).

## Assumptions

- Directness convention: for music claims (all four C08 reasons are about music formats), direct means measured on symbolic music or music generation/encoding.
- Stance is judged against the original reason text; a work that supports only the revised (already-conceding) wording is "mixed" (same rule as the Clarifications).
- Crossref is used as an identity check and as a second search source for a subset of queries; OpenAlex is the primary index (arXiv via OpenAlex).
- No provider spend, no LLM APIs, no Semantic Scholar, no paywall bypass.
