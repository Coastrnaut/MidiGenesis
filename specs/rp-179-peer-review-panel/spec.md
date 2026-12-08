# Feature Specification: Peer-review panel pass over the 20 paper claims (RP-179)

**Feature Directory**: `specs/rp-179-peer-review-panel`
**Created**: 2026-12-04
**Status**: Draft
**Input**: Owner request (2026-12-04): "use openalex allowance to further develop the paper, find more counter
arguments and document them, look for ways to strengthen the claims, they need to be read and checked as if from the
perspective of peer reviewers. think of what other people would think about it, find corresponding evidence, write
down counter arguments and points, document the claims strength and make them stronger by analyzing them all deeply
from other perspectives. use the openalex allowance wisely". Research feature (doc-only).

## Context

The paper (docs/lab/paper/manuscript.md) argues 20 claims (C01..C20), each with four reasons backed by counted
evidence links in `lit/CXX.json`. Earlier work already ran one blind literature red team per claim (RP-138..157) and
many accuracy review rounds. Those red teams argued the opposite of each claim from the literature. They did not read
the paper the way referees from different fields would read it, and they did not systematically search work that
cites the paper's key sources, which is where later disputes, failed replications and newer results appear.

## Clarifications

### Session 2026-12-04

- Q: What scale and rubric grade a claim's strength? → A: Four grades. A: every reason has direct, independently
  verified evidence and no unanswered major objection. B: evidence is mostly indirect or from few unreplicated studies,
  and every major objection is answered. C: at least one major objection is answered only by a concession or a
  narrowed scope that leaves the claim mainly design rationale. D: an unanswered major objection or a reason without
  counted evidence. Grades are given before and after the pass by the same rubric.
- Q: Which reviewers cover which claims? → A: MIR: C01 C02 C03 C13 C15 C16 C17 C18. LLM agents: C01 C04 C05 C06 C11
  C12. HCI and co-creativity: C04 C07 C08 C09 C15 C17 C18 C19. Evaluation statistics and reproducibility: C02 C06 C13
  C14 C16 C20 and the method and results sections. Software systems: C07 C08 C09 C10 C11 C12 C19 C20. Ethics, law and
  creative practice: C03 C05 C10 C14 C18 C19 and the framing. Every claim has at least two reviewers.
- Q: Where do the outputs live? → A: `docs/lab/paper/archive/review-wave1/` (reviewer reports `<field>.md` and `<field>.json`,
  `oa-calls.jsonl`, `claim-strength.md`, `objections.md`); verifier files `docs/lab/paper/evidence/literature/review-round15-*.json`;
  downloaded full text in the gitignored `out/rp179/`.
- Q: Which sources start the citation chase? → A: For each covered claim, the two to four counted links with the
  most weight (direct links first, then those most cited); a reviewer looks at works citing them, newest first, and
  only then runs keyword searches for what the chase did not cover.
- Q: Where does the manuscript answer the reviewers? → A: A new subsection "7.1 Objections from a simulated review
  panel" inside section 7 (Threats to validity), listing each major objection with its answer type and the place in
  the paper where the change landed; the paper states that the panel was simulated, not a real review.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read every claim as referees from six fields would (Priority: P1)

The owner wants to know what reviewers from the fields the paper touches would object to before a real review does:
music information retrieval and symbolic generation; LLM agents and tool use; HCI and co-creativity; evaluation
statistics and reproducibility; software systems and data integrity; ethics, law and creative practice.

**Why this priority**: a claim that one field accepts can fail in front of another; objections found now can be
answered, found later they cost a rejection.

**Independent Test**: each reviewer report can be read on its own and lists, per claim it covers, its objections with
severity, the evidence behind each objection and the question it would ask the authors.

**Acceptance Scenarios**:

1. **Given** the outline, the manuscript and the existing red-team register, **When** a reviewer reads the claims
   assigned to its field (every claim is assigned to at least two reviewers), **Then** its report records a summary,
   strengths, objections (each with severity major/minor, the claim and reason it targets, and evidence or reasoning),
   questions to the authors and a recommendation.
2. **Given** an objection that an earlier red team or review round already raised and the paper already answers,
   **When** the reviewer checks the red-team register and counterarguments, **Then** the objection is marked
   "already answered" with the place of the answer, or "answer insufficient" with the reason.

---

### User Story 2 - Find newer, contrary and supporting evidence within a small, metered budget (Priority: P1)

The owner wants the OpenAlex allowance used wisely: every call counted, the cheap call types preferred, and the
search aimed at the evidence that most changes a claim's strength.

**Why this priority**: the key budget is 1 USD per day and shared with other research work; waste blocks later work.

**Independent Test**: the call log lists every OpenAlex call with reviewer, call type, query, cost and remaining
budget; its total cost is within the pass cap and no call was made when the remaining daily budget was at the floor.

**Acceptance Scenarios**:

1. **Given** a reviewer, **When** it searches, **Then** it starts from the paper's counted key sources and checks the
   works that cite them (cheap citation pages) before it runs keyword searches (ten times the cost), and each call is
   logged.
2. **Given** the pass has spent its cap, or the remaining daily budget has reached the floor, **When** a reviewer
   asks for another call, **Then** the call is refused and the reviewer continues with what it has.
3. **Given** a candidate work, **When** a reviewer cites it, **Then** the reviewer has read its open-access full text
   (or records that only the abstract was available and does not use it for a finding).

---

### User Story 3 - Verify every new link independently before it counts (Priority: P1)

**Why this priority**: the paper counts a link only after an independent review; a reviewer's own reading is not
enough.

**Independent Test**: each new link in `lit/CXX.json` has a matching entry in a `lit/review-round15-*.json` file
written by a different agent, with identity, locator, finding accuracy and verdict.

**Acceptance Scenarios**:

1. **Given** a candidate link from a reviewer, **When** the verifier re-opens the source, **Then** it records identity
   ok, locator checked, finding accurate and a verdict (supports, contradicts, irrelevant), or the reason it fails.
2. **Given** a link that fails verification, **When** integration runs, **Then** it does not count and its objection
   is answered without it or withdrawn.

---

### User Story 4 - Answer every objection and record each claim's strength (Priority: P1)

**Why this priority**: the owner asked for claims "documented" for strength and made stronger, which means each
objection gets an answer that changes the argument where needed, not a restatement.

**Independent Test**: the strength register lists all 20 claims with a grade before and after, the strongest
objection, its answer type and the remaining weakness; every major objection in the reviewer reports appears in it
or in the counterarguments with an answer.

**Acceptance Scenarios**:

1. **Given** a verified objection, **When** the lead answers it, **Then** the answer is one of: defend (with verified
   evidence), narrow (claim or reason wording changed), concede (the limitation is stated in the paper) or drop (the
   reason is removed), and the change is recorded in the claim's wording log.
2. **Given** all answers, **When** the outline is regenerated, **Then** the counterarguments and red-team register are
   regenerated from the claim files and the manuscript gains a section answering the reviewer objections.

### Edge Cases

- A reviewer finds a work that seems to refute a claim but is a preprint or a position paper: it is recorded with its
  type, and a finding from it is not stated as established.
- A candidate is paywalled: only open-access copies are used; no paywall or bot-check bypass.
- Two reviewers raise the same objection: the lead merges them and keeps both reviewers' evidence.
- The OpenAlex budget resets during the pass: the pass cap still applies across both daily windows.
- An objection targets measured results of the pinned build: the answer cannot rerun experiments (results stay
  attributed to the pin); it narrows wording or states the limitation, or names the Round 6 experiment that tests it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Six reviewer reports MUST exist, one per field, each with summary, strengths, objections, questions and
  recommendation, and every claim C01..C20 MUST be covered by at least two reviewers.
- **FR-002**: Each objection MUST name its target (claim, and reason where it applies), its severity (major or minor),
  its basis (a cited work with locator, or a stated reasoning gap) and its status against prior answers (new, already
  answered, answer insufficient).
- **FR-003**: Every OpenAlex call MUST go through one metering tool that sends the key only as a bearer header read
  from the gitignored key file, never logs or prints the key, logs reviewer, call type, query, cost and remaining
  budget, and refuses a call when the pass cap (0.60 USD) is spent or the remaining daily budget is at or below the
  floor (0.03 USD).
- **FR-004**: Reviewers MUST check works citing the paper's counted key sources before using keyword searches, and
  each reviewer MUST stay within a per-reviewer share of the pass cap (0.10 USD).
- **FR-005**: A finding MUST rest on full text read by the reviewer (open access only); abstracts alone MUST NOT
  support a finding; quotes MUST stay under 15 words.
- **FR-006**: New links MUST be added to `lit/CXX.json` (as contrary entries or support links) only with an
  independent verifier entry in `lit/review-round15-*.json`; unverified links MUST NOT count.
- **FR-007**: The lead MUST answer every major objection (defend, narrow, concede or drop) and record the answer in
  the claim file's wording log or red-team response, and in the strength register.
- **FR-008**: The strength register MUST grade every claim before and after the pass on the A-D rubric of the
  Clarifications, and name its strongest objection, answer and remaining weakness.
- **FR-009**: The counterarguments, red-team register and outline MUST be regenerated by the existing integration
  tool after the claim files change, and the manuscript MUST gain subsection 7.1 answering the reviewer objections and stating that the panel
  was simulated.
- **FR-010**: Measured results MUST stay attributed to the pinned build f30c9b8d; no experiment reruns, no paid
  model calls, no product changes.
- **FR-011**: The ledger entry RP-179, the task list and status file MUST be updated as work lands.

### Key Entities

- **Reviewer report**: one per field; objections, strengths, questions, recommendation.
- **Objection**: target claim/reason, severity, basis, prior-answer status, proposed answer.
- **Candidate link**: a work with identity, locator, finding, directness and side (contrary or support).
- **Verification entry**: an independent reviewer's verdict on a candidate link.
- **Call record**: one metered OpenAlex call.
- **Strength entry**: per claim grade before/after, strongest objection, answer, remaining weakness.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 reviewer reports written; 20 of 20 claims covered by at least 2 reviewers.
- **SC-002**: Total OpenAlex spend of the pass is at or below 0.60 USD, with 100% of calls logged and 0 calls made
  below the floor.
- **SC-003**: 100% of new links that count have an independent verification entry; 0 counted links rest on abstracts.
- **SC-004**: 100% of major objections have an answer of a named type; 20 of 20 claims have before and after grades.
- **SC-005**: The integration tool and the paper's documentation checks run with 0 errors after the change.
- **SC-006**: All checklists of the feature have 0 unticked items.

## Assumptions

- The OpenAlex prices measured on 2026-12-04 hold: keyword search 0.001 USD, citation or filter page 0.0001 USD,
  single-work lookup free; the key's daily budget is 1 USD and resets at midnight UTC.
- arXiv and publisher open-access copies are reachable; Crossref works for identity checks; Semantic Scholar is not
  used.
- The existing review numbering ends at round 14; this pass uses round 15.
- Reviewer and verifier agents run in parallel with disjoint output files; the lead alone edits `lit/CXX.json`,
  integration outputs and the manuscript.
