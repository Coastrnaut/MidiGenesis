# Feature Specification: Argument node C12, budget reservation and bounded calls (RP-129)

**Feature Branch**: `research/paper` (no MG ID; research ledger task RP-129, kind argument, priority P1)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "RP-129 Argument C12. Write the C12 argument node to
docs/lab/paper/argument-nodes/C12.md (new file; the lead merges it into argument-map.md). Six fields: final wording,
warrant, qualifiers, strongest counterargument with rebuttal or concession, bearing experiments X1-X7, edges. About
250 words. Depends on RP-082..RP-085. Reuse the definitions of specs/rp-002-argument-nodes."

## Context

- Original claim: "Budget reservation and bounded calls can improve operational predictability."
- Revised claim (lit/C12.json, after f274dff4): budget reservation, per-role shares, at-most-once dispatch and
  explicit stop reasons can make spending and incompleteness of LLM calls predictable and visible; supported in each
  home field and, for spend caps and stop reasons, in LLM studies (several preprints); not a measured predictability
  gain for LLM music tools.
- Reasons: R1 LLM call costs are large, heterogeneous and not bounded by the model, so the caller caps spend before
  dispatch; R2 per-consumer shares insulate consumers; R3 after an uncertain failure the caller cannot know whether a
  call ran, so record-before-dispatch and no automatic resend prevent silent duplicate billing; R4 bounded runs return
  partial results whose quality and stop reason must be reported.
- Counted links (matrix, 2026-12-03): R1 4 (1 direct), R2 2 (0 direct), R3 4 (0 direct), R4 4 (2 direct). Scout
  candidates are merged by RP-082..RP-085 and await re-review.
- Strongest counterargument (counterarguments.md, C12): predictability may come mostly from provider-side limits and
  cheaper models (FrugalGPT); strict caps and no-resend reduce completion and availability; idempotent retry
  (Ramalingam and Vaswani) is a safe alternative to no-resend.
- Pillar P5 (bounded operation and honest evaluation) with C10, C11, C13, C14, C19; the map says "C10-C12 bound the
  cost of P3".
- Experiments: no X experiment uses a network or provider and none spends money (experiments.md §2); the only cost
  data are exploratory provider observations (§4, P1a: 1.21 USD for two Claude songs; Qwen reasoning 94% of output),
  which are not confirmatory.

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults (no owner questions asked; brief rule).

- Q: Final wording length? → A: One sentence: caller-side budget reservation, per-role shares, at-most-once dispatch
  and explicit stop reasons can make the spend and incompleteness of LLM calls bounded and visible; a predictability
  gain for LLM music tools is not measured. Mechanism details go to the warrant.
- Q: Which experiments does the node cite? → A: It states that X1-X7 test none of the four mechanisms (no network, no
  spend). It may cite X4 (stale, locked and invalid edits refused with state unchanged) only as a substrate property
  related to refusing uncertain work, labelled as such, and §4 provider observations only as exploratory cost
  heterogeneity (R1), never as confirmatory.
- Q: Which edges? → A: Qualifies P3 (bounds the cost of C04, C05, C06: roles, tools and revision rounds spend
  calls); depends on C09 (record-before-dispatch needs durable versioned state); depends on C11 (one provider-neutral
  layer applies caps to local and remote providers alike); depends on C10 (budget checks run in the same consent and
  boundary pipeline). Only the contract relations (supports, depends on, qualifies) are used. Each
  edge marked for confirmation in the lead's thesis step.
- Q: Statements resting on merged, unreviewed links? → A: Marked "(pending re-review)"; none rests on such a link
  alone. Closure counts only reviewed links.
- Q: Word limit? → A: All node text including field labels; target about 250, hard limit 275.
- Q: Strongest counterargument choice? → A: The provider-limits / availability trade-off entry, because if true it
  undercuts R1 (provider max_tokens suffices), R2 (provider rate limits) and R3 (idempotent retry); it is conceded in
  part (trade-off is real) and answered on scope (provider limits are per call, not per project or per role, and LLM
  calls offer no idempotency guarantee in the cited works).
- Q: Audit trace (word count, traceability)? → A: Kept inside this feature directory.
- Q: `.specify/feature.json`? → A: Not written. `checklists/argument.md` stays open for the independent reviewer.
- Q (clarify pass): Which reason texts does the node use if RP-082..RP-085 leave a reason's wording unchanged? → A: The `revised_text` in `lit/C12.json` as it stands after Phase B; any later change reopens the node.
- Q (clarify pass): How are exploratory provider costs (experiments.md §4) phrased? → A: As one clause labelled exploratory (one run per cell, not matched), supporting only that costs vary by provider and model, never a predictability result.
- Q (checklist review 2026-12-03): Which counterargument does the delivered node use, and why? → A: The RP-149 red-team objection (spend predictability is bought with completion predictability; caps truncate, fixed limits cut multi-call interactions, no-resend waits out incidents, false completions end normally). If true it undercuts all four reasons, against three for the register entry, so FR-004 selects it. The response concedes the completion cost and answers on scope (spend is bounded by construction; completion cost unmeasured); it needs no evidence beyond `lit/C12.json` and `redteam-C12.json`. The register entry's provider-limits and idempotent-retry points stay in `lit/C12.json` `counterargument` as earlier objections.
- Q (checklist review 2026-12-03): Which final wording governs? → A: The current `revised_claim` in `lit/C12.json` (after the RP-149 red team and review rounds 3-6), shortened to one sentence (semicolons allowed). The earlier one-sentence wording above is the planning baseline. The sentence must say explicitly that no (net) predictability gain is measured.
- Q (checklist review 2026-12-03): How exactly are words counted? → A: Whitespace-separated tokens in the six field bodies including their bold labels, excluding the `###` heading and the Check line, as counted in `lit/review-round5-C12.json` and `lit/review-round6-C12.json`. Target about 250, hard limit 275. This supersedes "all node text including field labels" above and "counted over the whole block" in contracts/node.md.
- Q (checklist review 2026-12-03): How is the C10 edge written? → A: As "qualified by C10 (consent)", the inverse reading of C10's "qualifies ... C12", so both nodes agree (review rounds 5-6). The planned "depends on C10" is replaced. Edges to C05, C06 and C09 are marked unreciprocated, because those nodes do not name C12. Allowed relations stay supports, depends on, qualifies (with "qualified by" as the inverse of qualifies); "related to" is not allowed.
- Q (checklist review 2026-12-03): Does `trace.md` have to match the node after later rounds? → A: Yes. SC-002 is checked against `trace.md`, so every rewrite of the node in a review round must update `trace.md` in the same pass.


## User Scenarios & Testing *(mandatory)*

### User Story 1 - Complete C12 node (Priority: P1)

A reader or reviewer opens the C12 node and sees the final wording, why the four reasons jointly entail it, its
limits, the strongest objection with its answer, what the paper's own experiments do and do not show, and how C12
connects to other claims.

**Why this priority**: The node is the deliverable of RP-129.

**Independent Test**: `docs/lab/paper/argument-nodes/C12.md` has six labelled fields, about 250 words or fewer, and
each factual statement traces to a counted or merged link in `lit/C12.json`, a counterarguments.md entry or an
experiments.md result.

**Acceptance Scenarios**:

1. **Given** RP-082..RP-085 are implemented, **When** the node is written, **Then** it uses their final reason texts
   and argument notes.
2. **Given** no X experiment tests budgets, shares, resend or stop reasons, **When** the experiments field is written,
   **Then** it says so and labels any cited result as substrate or exploratory.
3. **Given** no measured predictability gain for music tools, **When** the final wording is written, **Then** that gain
   is stated as not measured.
4. **Given** the strongest counterargument, **When** written, **Then** it is conceded in part and answered on scope.

### User Story 2 - Edges consistent with the combined thesis (Priority: P2)

**Independent Test**: Each edge names its target claim, relation (supports, depends on, qualifies) and a one-line
justification; no circular support.

### Edge Cases

- RP-082..RP-085 change a reason's wording after drafting: the node is reopened.
- A merged link is rejected at re-review: no statement depends on it alone.
- An edge conflicts with the C09, C10 or C11 node: recorded for the lead, not resolved here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The node MUST have six fields: final wording, warrant, qualifiers, strongest counterargument with
  rebuttal or concession, bearing experiments, edges.
- **FR-002**: The warrant MUST explain in "claim, because ..." form why R1-R4 jointly entail the claim.
- **FR-003**: Every factual statement MUST trace to a link in `lit/C12.json`, a counterarguments.md entry or an
  experiments.md result; repository experiments MUST NOT be presented as literature.
- **FR-004**: The strongest counterargument MUST be, among the `counterarguments.md` C12 entry and the RP-149 red-team
  objection (`strongest_counterargument` in `lit/redteam-C12.json`, carried into the `counterargument` of
  `lit/C12.json`), the one that would undercut the most of R1-R4 if true; ties go to the red-team objection.
- **FR-005**: Bearing experiments MUST be stated with actual results, including that none tests C12's mechanisms, and
  exploratory observations MUST be labelled exploratory.
- **FR-006**: The node MUST be about 250 words or fewer (hard limit 275) and MUST NOT claim measured predictability
  gains or better music.
- **FR-007**: The node is written only to `docs/lab/paper/argument-nodes/C12.md`; `argument-map.md` is not edited; no
  git writes; no `.specify/feature.json` edits.
- **FR-008**: The node MUST NOT be written before RP-082..RP-085 are implemented (Phase B order).
- **FR-009**: Statements resting on merged links awaiting re-review MUST be marked "(pending re-review)" and MUST NOT
  rest on such a link alone.

### Key Entities

- **Claim node**: claim ID, final wording, warrant, qualifiers, counterargument, rebuttal or concession, bearing
  experiments, edges.
- **Edge**: from, to, relation, justification.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 fields present.
- **SC-002**: 0 untraced factual statements in a self-audit of the node.
- **SC-003**: Word count at most about 250 (hard limit 275).
- **SC-004**: 0 statements claiming a measured predictability gain or better music.
- **SC-005**: Every edge names relation and justification.

## Assumptions

- The adversarial check and manuscript alignment (RP-002 FR-007, FR-008) are done by the lead after merging.
- Definitions of `specs/rp-002-argument-nodes` apply unchanged.
- Implementation waits for the lead's "proceed" and for RP-082..RP-085.
