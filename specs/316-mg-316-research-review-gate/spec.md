# Feature Specification: MG-316 Research review gate

**Feature Branch**: `316-mg-316-research-review-gate`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-316 Research review gate: Expand initial register to 40+ verified authoritative sources and map design decisions. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: Independent review, links, dates, source limitations and acceptance mapping; no speculative legal-clearance claims. Preserve existing functionality and approved Round 3 decisions."

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented defaults (owner rule: work autonomously).

- Q: How is a source identified as a "primary music co-creation study"? → A: Listed in a dedicated table in the review (source ID, study design, population); each listed ID must exist with verification level full text, abstract or publisher page and be an empirical study of people making music with an AI system.
- Q: How does the checker know the decision map is complete? → A: Decisions carry IDs D-3xx/D-4xx/D-5xx/D-6xx by plan section; each of sections 3, 4, 5 and 6 must have at least one decision, each section-3 table row must have its own decision, and every row needs sources, hypothesis and owners.
- Q: Does a "bibliographic record" or abstract-only source count toward the 40? → A: Bibliographic record does not count; abstract does count but the review must flag abstract-only sources that back strong claims.
- Q: May the review edit other agents' entries? → A: Only to correct factual defects found in review (wrong URL, overclaim wording), each listed in the independent-review table; otherwise findings are recorded, not rewritten.

## User Scenarios & Testing *(mandatory)*

The "users" of this feature are the project owner, the lead integrator and every later Round 3 feature author
(MG-317..MG-581) who must justify a design choice with evidence.

### User Story 1 - Trace a design decision to evidence (Priority: P1)

A feature author working on, for example, the durability policy opens the research review, finds the decision
"WAL plus synchronous FULL, verify effective pragmas", sees which verified sources support it, the testable
hypothesis it implies, the owning feature IDs, and the stated limits of the evidence.

**Why this priority**: Section 3 of the plan says research must yield decisions, not an ornamental bibliography.
Without a decision map the register cannot steer engineering.

**Independent Test**: Pick any decision listed in plan sections 3-6; the review lists it with at least one
existing Round 3 source ID, a test hypothesis and at least one owning MG ID in MG-302..MG-581.

**Acceptance Scenarios**:

1. **Given** the review, **When** the author looks up any decision ID, **Then** every cited source ID exists in
   the register and its feature IDs are valid Round 3 IDs.
2. **Given** a decision whose evidence is weak or contradicted, **When** the author reads its row, **Then** the
   contradiction or limitation is stated and not hidden.

---

### User Story 2 - Confirm the register meets the 40+ / five-study threshold (Priority: P1)

The lead runs the gate check and learns whether the Round 3 register has at least 40 verified sources (verification
level other than "bibliographic record"), at least five primary music co-creation studies, every source with a
URL, access date, exact section and limits, and every source named in the plan's section-3 table present.

**Why this priority**: This is the feature's acceptance gate and blocks the research phase from closing.

**Independent Test**: Run the checker on the committed register; it reports OK. Run it on mutated copies (a
missing limit, too few sources, a missing section-3 source, an unmapped decision); each fails with a named error.

**Acceptance Scenarios**:

1. **Given** the committed register, **When** the check runs, **Then** it passes and prints the counts.
2. **Given** a copy where one section-3 source is removed, **When** the check runs, **Then** it fails naming it.

---

### User Story 3 - Read an independent critique of the Round 3 entries (Priority: P2)

The owner reads an independent-review section that examines other agents' Round 3 source entries critically,
flags overclaims (e.g., an abstract-only source used for a strong claim, a study's population over-generalised,
a bibliographic-record-only source counted as verified) and records the resolution for each.

**Why this priority**: The plan asks for "independent review"; without it the register can silently overstate.

**Independent Test**: The review section lists findings with source IDs, a severity and a resolution, and the
bibliographic-only Logic Pro entry (S322, if present) is explicitly addressed.

**Acceptance Scenarios**:

1. **Given** a source verified only as an abstract, **When** it backs a decision, **Then** the review notes the
   evidence strength.

### Edge Cases

- A section-3 table source cannot be read in full (e.g., Apple support page renders only metadata): record
  it with its real verification level and do not count it as verified.
- Two sources with the same URL under different IDs: report as duplicate in the review, no silent merge.
- The parallel research branch (S310-S344) is not yet merged: the review must be re-run after merging main.
- Source wording that implies legal clearance: forbidden; the checker rejects it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST hold at least 40 Round 3 sources (IDs S300 and above) whose verification level is
  "full text", "abstract", "official page" or "publisher page".
- **FR-002**: At least five of those MUST be primary music co-creation studies (empirical human-AI music creation
  research), each tagged in the review.
- **FR-003**: Every Round 3 source MUST have URL, access date, exact section (locator), verification level and a
  non-empty limitation.
- **FR-004**: Every source named in the plan's section-3 evidence table (13 rows) MUST be present in the register,
  matched by URL.
- **FR-005**: New sources added by this feature MUST use IDs S450-S469 only and be verified by a read-only fetch.
- **FR-006**: The review document MUST contain a decision map: each design decision from plan sections 3-6 with a
  decision ID, cited source IDs, test hypothesis and owning feature IDs.
- **FR-007**: The review MUST include sections on limitations, contradicting evidence and an independent review of
  other Round 3 entries with flagged overclaims and resolutions.
- **FR-008**: The review and register MUST contain no legal-clearance claims (no "cleared for use",
  "non-infringing", "does not infringe").
- **FR-009**: An offline checker MUST enforce FR-001..FR-004, FR-006 and FR-008 and MUST be registered as a CTest
  with a negative test suite.

### Non-functional requirements

- **NFR-001**: Checks run offline with the standard library only, in under 10 seconds.
- **NFR-002**: Existing register checks (`research_check.py`) and Round 2 entries remain unchanged and passing.

### Non-goals

- No systematic full-text literature review; no human participant study; no legal opinion.
- No change to product code, ledger, owner-review or feature-evidence files.

### Error states

- Checker exits 1 with one `ERROR` line per violation; exits 2 on unreadable input.

### Data ownership

- `docs/research/sources.json` and `source-register.md` are shared, append-only for this feature (S450-S469).
- `docs/round3/research/research-review.md` is owned by MG-316.

### Key Entities

- **Source**: register entry (ID, title, author, date, URL, locator, verification level, claim, limits, informs).
- **Decision**: ID, plan section, statement, sources, test hypothesis, owning features.
- **Review finding**: source ID, issue, severity, resolution.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of plan section 3-6 decisions listed in the review are mapped to at least one source and one
  owning feature.
- **SC-002**: At least 40 verified Round 3 sources and at least 5 primary co-creation studies are counted by the
  checker.
- **SC-003**: 13 of 13 section-3 table sources are present.
- **SC-004**: Every negative mutation in the test suite is rejected.

## Assumptions

- Decisions are enumerated by the MG-316 author from plan sections 3-6 as atomic statements; the list is the
  authoritative set for the checker (the checker verifies the map is complete against that list).
- "Verified" means the verification level is not "bibliographic record".
- Access date 2026-11-30 for new entries.
- Dependency MG-315 is sequencing only; this feature reviews whatever Round 3 sources exist on main at merge time.
