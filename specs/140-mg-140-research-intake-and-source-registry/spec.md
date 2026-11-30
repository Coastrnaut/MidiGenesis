# Feature Specification: MG-140 Research intake and source registry

**Feature Branch**: worktree branch (spec directory `140-mg-140-research-intake-and-source-registry`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-140 Research intake and source registry: Deep web research of primary music theory, MIR, algorithmic composition, prior art, legal status and official API specs; map every new feature (MG-137..MG-301) to evidence. Deliverables: docs/research/source-register.md (human-readable register), docs/research/sources.json (machine-readable), stdlib checker scripts/research_check.py run with python -I, unittest tests/scripts/test_research_check.py registered as CTest governance.research_register. Acceptance: at least 40 reviewed primary/authoritative references with DOI/URL, access date, limitations, provenance and actionable decisions; no invented citations; every MG-137..MG-301 mapped to a source or an explicit 'no external source needed' rationale. Preserve historical gates; no C++ changes; no PDFs or copyrighted text committed."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: What makes a source "reviewed" and countable toward the 40 minimum? → A: Its existence and metadata were confirmed by live retrieval on 2026-11-30 (publisher/DOI page, Crossref/Semantic Scholar/library record, official documentation or repository page) and the recorded claim is limited to what the recorded verification level supports; levels are `full text`, `abstract`, `official page`, `publisher page`, `bibliographic record`. Bibliographic-only entries count but may not carry content claims beyond scope.
- Q: Does the automated check contact the network to re-verify URLs? → A: No. The check is offline and validates format only (https/http scheme, host present, no spaces; DOI pattern `10.NNNN/...`); online re-verification is a documented manual development step, consistent with the offline default.
- Q: Where does the list of active feature IDs come from? → A: The fixed range MG-137..MG-301 (165 IDs) defined by autocreator.md section 5; the check derives it from the range, not from the ledger, so it never depends on mutable ledger state.
- Q: Which wording counts as a forbidden clearance claim? → A: Case-insensitive phrases asserting clearance: "cleared for use", "does not infringe", "non-infringing". Negative statements such as "not clearance" remain allowed.
- Q: Must DOIs/URLs be unique across entries? → A: Yes for DOIs (a duplicate DOI is a duplicate source); URLs may repeat only when two entries are distinct pages of one living documentation site, so the check enforces unique `id` and unique non-empty DOI.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Implementer finds verified evidence for a feature (Priority: P1)

An engineer (human or agent) about to start any round-2 feature (MG-141..MG-301) opens the source
register, looks up the feature ID and finds the verified sources that inform it, each with the exact
claim, where in the source it was checked, its limitations, its license provenance and the
concrete design or test decision derived from it.

**Why this priority**: autocreator.md section 3 requires reading the register before implementing;
without verified, feature-mapped evidence later features would rely on memory or invented citations.

**Independent Test**: Pick any feature ID from MG-137..MG-301; the register lists at least one source
or an explicit "no external source needed" rationale for it.

**Acceptance Scenarios**:

1. **Given** the register, **When** an engineer looks up MG-262 (tonal tension descriptors), **Then** they find tension sources with claims, limitations (style dependence, opposing findings) and decisions.
2. **Given** the register, **When** an engineer looks up MG-168 (Claude Messages API), **Then** they find the official documentation pages with access date and the instruction to re-verify the living document before coding.
3. **Given** a feature with no external dependency (e.g. a UI or reconciliation feature), **When** looked up, **Then** a written rationale explains why no external source is needed.

---

### User Story 2 - Reviewer confirms no invented or incomplete citations (Priority: P1)

A reviewer runs one automated check that confirms the machine-readable register has at least 40
entries, every required field is filled, IDs are unique, URLs are well formed, the access date is
recorded and every active feature ID is covered.

**Why this priority**: "No invented citations" and "at least 40 reviewed references" are the
acceptance gate; an automated check makes the gate repeatable in the native test suite.

**Independent Test**: Run the check on the committed register (passes) and on deliberately broken
copies (each fails with a message naming the defect).

**Acceptance Scenarios**:

1. **Given** the committed register, **When** the check runs, **Then** it exits 0 and reports source count and feature coverage.
2. **Given** a copy with 39 entries, **When** the check runs, **Then** it fails citing the minimum.
3. **Given** a copy with an empty limitation, a duplicate ID, a malformed URL, a missing access date, an uncovered feature ID or an unknown feature ID, **When** the check runs, **Then** it fails and names the entry and field.

---

### User Story 3 - Owner sees legal and license risk honestly (Priority: P2)

The owner reads the register's license notes: which reference software is GPL or non-commercial and
therefore not reusable, and explicit statements that nothing is claimed as cleared.

**Why this priority**: The constitution forbids clearance claims and copied code; risks must be
visible before generation strategies are implemented.

**Independent Test**: Every register entry carries license/provenance notes; the checker rejects any
entry text claiming clearance or non-infringement.

**Acceptance Scenarios**:

1. **Given** the register, **When** the owner reads the license notes, **Then** each entry shows its licence and provenance.
2. **Given** an entry whose provenance claims "cleared for use" or "does not infringe", **When** the check runs, **Then** it fails.

---

### Edge Cases

- Source verified only at bibliographic/abstract level: allowed, but the verification level is recorded and decisions avoid attributing unread content.
- Living official documents (API, MCP, LM Studio) that change: access date recorded; decision states re-verification at the implementing feature.
- Sources that could not be verified: excluded from the counted register and listed separately with the reason.
- Conflicting findings between sources (e.g. tension models vs. parametric tension): recorded as limitations/opposing findings, not hidden.
- Register JSON malformed or missing: check fails with a clear message, never a traceback-only crash.
- Feature IDs outside MG-137..MG-301 referenced: check fails (typo protection).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide a machine-readable source register with at least 40 entries, each a reviewed primary or authoritative source.
- **FR-002**: Each entry MUST record: unique id, category, full citation (title, authors, year, venue), DOI or stable URL, access date, verification level and route, paraphrased claim, locator (section/page/abstract), limitations or opposing findings, license/provenance notes, derived design or test decision, and the MG IDs it informs.
- **FR-003**: Every feature ID MG-137..MG-301 MUST be mapped to at least one existing source id or to an explicit written rationale beginning "No external source needed:"; each source's informed-feature list MUST agree with the feature map.
- **FR-004**: Sources that could not be verified MUST be excluded from the counted register and listed with the reason.
- **FR-005**: No register entry may claim clearance or non-infringement.
- **FR-006**: A human-readable register document MUST present the same sources grouped by category, a feature-to-source map, the exclusions and the license notes; the existing initial survey MUST be preserved.
- **FR-007**: An automated, offline check MUST validate FR-001..FR-005 mechanically (counts, required fields non-empty, unique ids and DOIs, URL and DOI well-formedness, ISO access date, verification level from the allowed set, coverage of the fixed range MG-137..MG-301, unknown feature IDs, references to non-existent source ids, source/feature-map consistency, forbidden clearance phrases) and exit non-zero with entry/field-specific messages on failure. It MUST NOT perform network access.
- **FR-008**: The check MUST be part of the native governance test suite and its tests MUST be written and observed failing before the checker exists.
- **FR-009**: No PDFs, copyrighted text beyond short paraphrase, third-party code or corpora MUST be committed; claims are paraphrased in own words.
- **FR-010**: Historical gates, ledger, README, gate scripts and C++ sources MUST remain unchanged by this feature.

### Key Entities

- **Source entry**: one verified reference with the FR-002 fields.
- **Feature map entry**: an MG ID with its source IDs or a no-source rationale.
- **Exclusion record**: an unverified candidate with the reason it was excluded.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: At least 40 verified sources recorded (target 60+ across theory, rhythm/MIR, evaluation, algorithmic composition and official specifications).
- **SC-002**: 165 of 165 active feature IDs covered by a source or a rationale.
- **SC-003**: 100% of entries have every required field non-empty; zero duplicate ids; zero malformed URLs.
- **SC-004**: Each of at least 8 negative cases (too few entries, empty field, duplicate id, malformed URL, bad date, uncovered ID, unknown ID, clearance claim) is detected by the check.
- **SC-005**: The governance test group passes in the native Debug test run with the new test included.

## Assumptions

- Access date for all entries is 2026-11-30 (research date of this feature).
- Verification by web retrieval of publisher pages, DOI/Crossref/Semantic Scholar records, official documentation and repository pages; full-text reading is not required for every source but the verification level must be honest.
- The machine-readable file is `docs/research/sources.json` (the initial survey's suggested name `round2-sources.json` is superseded by the owner's MG-140 instruction; the survey is updated to point to it).
- No owner approval is required because nothing is downloaded into the repository and no network is used by the product.
