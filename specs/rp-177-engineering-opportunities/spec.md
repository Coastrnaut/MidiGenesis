# Feature Specification: New engineering directions from the evidence corpus (RP-177)

**Feature Branch**: `research/paper` (feature directory `specs/rp-177-engineering-opportunities`)

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "RP-177 (research, doc-only). New engineering directions from the evidence corpus: survey counted works, contrary and red-team evidence, RP-176 re-read opportunity notes and open literature beyond the corpus, against the current product and the frozen Round 6 plan (184 features); propose >=12 novel, evidence-backed, agent-completable directions in docs/lab/eng-support/opportunities.md, each with title, novelty argument, >=2 read sources (work_key + locator, quote < 15 words), current-code gap (file:line), proposed change, falsifiable acceptance test, size S/M/L (split >3 h), placement, risks; constitution constraints; four parallel theme agents A-D; lead merges, dedups, ranks, hands top items to engineering."

## Clarifications

### Session 2026-12-04

Answered by the agent with documented defaults (no owner gate; research output only).

- Q: When does a candidate count as a duplicate of a Round 6 feature rather than a new direction? → A: when an R6
  feature's title, files or acceptance already require the same observable change (same behaviour tested by the
  same kind of test); a candidate that only shares a subsystem or adds a different observable is new, and the
  nearest R6 id is still named in the dedup table.
- Q: Can red-team or contrary works and RP-176 opportunity notes count as one of the two read sources? → A: yes for
  red-team and contrary works whose full text was opened; an RP-176 note is a pointer, not a source: it counts only
  through the work it re-read (work key + locator).
- Q: Which code tree do gap references use? → A: the research/paper worktree at the commit read (hash recorded per
  theme file); a reference to the paper pin 6e97dd06 is allowed when it names that pin.
- Q: How are the top 8 for the handoff chosen when scores tie? → A: by rubric score, ties broken by evidence
  strength, then smaller size, then direction id.
- Q: Is there a minimum per theme in the merged list? → A: no per-theme minimum in the merged 12; each theme file
  holds at least 4 candidates (SC-008) so every theme is surveyed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Engineering receives a ranked list of new, evidence-backed directions (Priority: P1)

The engineering lead opens one document, `docs/lab/eng-support/opportunities.md`, and finds at least 12 engineering
directions for MidiGenesis that are not already in the frozen Round 6 plan. Each direction says what to build, why
the literature supports it, where the current code falls short (file:line), how to test it, how big it is and where
it would be placed.

**Why this priority**: this is the deliverable named in the ledger acceptance; without it nothing reaches
engineering.

**Independent Test**: count the directions in the merged document and check that every one carries all required
fields (see FR-003) with non-empty values.

**Acceptance Scenarios**:

1. **Given** the merged document, **When** a reader counts directions, **Then** there are at least 12 entries
   labelled "new" (Round 7 backlog proposal or owner decision), not counting "strengthens R6-xxx" entries.
2. **Given** any direction, **When** the reader checks its sources, **Then** at least two distinct works are cited,
   each with a work key and a locator (section, page, table or figure), and every quoted phrase is shorter than 15
   words.
3. **Given** any direction, **When** the reader opens its code gap reference, **Then** the cited file exists in
   the named tree and the cited line shows the stated gap (or the stated absence is confirmed by a recorded search).

---

### User Story 2 - No duplicate of Round 6 work reaches engineering as "new" (Priority: P1)

The engineering lead must not receive as new a direction that Round 6 already plans. Each candidate is checked
against the 184 Round 6 features; a match is downgraded to "strengthens R6-xxx" with only the new evidence attached.

**Why this priority**: duplicate proposals waste agent slots and the Round 6 plan is frozen.

**Independent Test**: the dedup table in the merged document lists every direction with the closest Round 6
feature id(s) inspected and a verdict (new / strengthens R6-xxx), and every R6 id cited exists in the proposal.

**Acceptance Scenarios**:

1. **Given** a candidate whose proposed change matches a Round 6 feature's scope, **When** dedup runs, **Then** it
   is listed under "Strengthens Round 6" with the R6 id and the new evidence, and not counted towards the 12.
2. **Given** every R6 id cited in the document, **When** checked against the proposal, **Then** each exists.

---

### User Story 3 - Directions respect the project's hard constraints (Priority: P1)

No direction requires a specialized neural music model, training, tokenizer expansion or distillation; none adds Qt
or network code to the core; none makes an outbound connection without consent; none imitates an artist; and each
can be completed by an agent without an owner gate (paid or local-model arms are optional and non-blocking).

**Why this priority**: a direction that breaks the constitution cannot be scheduled.

**Independent Test**: the constraint column of every direction states the result of each of the six checks;
a reviewer reading the proposed change finds no violation.

**Acceptance Scenarios**:

1. **Given** a literature technique that depends on a trained neural music model, **When** it is turned into a
   direction, **Then** it is either reformulated without training (for example as a procedural, search or prompting
   method) or rejected and logged under "Rejected candidates" with the constraint it breaks.

---

### User Story 4 - Top directions are handed to engineering (Priority: P2)

The research lead hands the top-ranked directions to the engineering session as Round 7 backlog proposals, each with
the finding, evidence, proposed change, acceptance test and suggested placement, as the owner's offload rule asks.

**Why this priority**: findings only matter when engineering can act on them; placement stays a proposal until the
owner starts Round 7.

**Independent Test**: the handoff section lists the handed-over direction ids and the handoff text exists in the
document (ready to be sent by the research lead).

**Acceptance Scenarios**:

1. **Given** the ranked list, **When** the handoff section is written, **Then** it contains the top 8 directions
   by rubric score (at least 12 qualify by FR-007) with a one-paragraph task brief each.

---

### Edge Cases

- A RP-176 re-read file is missing or not yet written when the theme agents run: the theme agent records which files
  it read and the lead re-scans the audit folder at merge time; missing files are listed, not blocking.
- A source's PDF is not cached or cannot be opened: the source cannot count as "read"; the direction needs another
  read source or is dropped.
- Two theme agents propose the same direction: the lead keeps one, merges the sources and records the merge.
- A direction is partly in Round 6: it is split into the covered part ("strengthens R6-xxx") and the uncovered part
  (new), each with its own entry.
- A gap file:line drifts because main moves: every reference names the tree it was read from (commit hash).
- Open literature is paywalled: only open-access copies count as read; abstracts alone do not count.
- A direction would exceed 3 hours of agent work: it is split into sub-directions of at most 3 hours each, or marked
  L with a split plan.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The work MUST draw candidates from four input classes and record which were read: counted works
  (evidence register and source list with cached PDFs), contrary and red-team evidence (red-team files and the
  counterarguments document), RP-176 re-read opportunity notes (where present), and open-access literature beyond
  the corpus.
- **FR-002**: Candidate generation MUST be split into four independent themes: (A) symbolic generation and
  constraint/search techniques, (B) LLM agents, tool use, verification, reliability and cost, (C) evaluation,
  metrics, listening-free validity and statistics, (D) HCI, co-creation, DAW workflow, accessibility, provenance
  and privacy. Each theme produces its own file `docs/lab/eng-support/opportunities-<theme>.md` (theme letters
  lower-case: a, b, c, d).
- **FR-003**: Every direction MUST carry these fields: id, title, theme, novelty argument (versus Round 6 and versus
  the literature), at least 2 read sources (work key + locator, optional quote under 15 words), current-code gap
  (file:line plus tree commit, or a recorded search proving absence), proposed change, falsifiable acceptance test
  (a measurable pass/fail condition), size (S up to 1 h, M up to 3 h, L over 3 h with a split into parts of at most
  3 h), placement (Round 7 backlog proposal / strengthens R6-xxx / owner decision), constraint check, and risks.
- **FR-004**: A source counts as "read" only if its full text was opened (cached PDF or open-access full text);
  abstract-only or title-only knowledge MUST NOT count. Red-team and contrary works count when read in full; an
  RP-176 opportunity note counts only through the work it re-read.
- **FR-005**: Every candidate MUST be checked against all 184 features of the frozen Round 6 proposal and the Round 6
  plan; candidates already covered MUST be placed as "strengthens R6-xxx" and excluded from the count of new
  directions. "Covered" means an R6 feature's title, files or acceptance already require the same observable change;
  sharing a subsystem alone is not coverage.
- **FR-006**: Every direction MUST pass the six constraint checks: no specialized neural music model, training,
  tokenizer expansion or distillation; Claude only via official API or MCP and local Qwen optional; core stays
  Qt-free and network-free; offline default with consent before any connection; no artist imitation; agent-completable
  with no owner gate. Failing candidates MUST be listed under "Rejected candidates" with the failed check.
- **FR-007**: The merged document MUST contain at least 12 new directions, ranked by a stated rubric whose criteria
  and weights are defined before ranking (in the plan) and applied identically to every direction.
- **FR-008**: The merged document MUST contain a dedup table (direction -> closest R6 ids inspected -> verdict) and a
  source table (work key -> locator -> directions using it -> read evidence).
- **FR-009**: The merged document MUST contain an engineering handoff section with the top 8 directions as Round 7
  backlog task briefs (finding, evidence, change, acceptance test, placement); ties in rubric score are broken by
  evidence strength, then smaller size, then direction id.
- **FR-010**: The work MUST NOT change product code, CMake, presets, tests, engineering specs or MG ids, and MUST NOT
  spend provider budget; all outputs are documents under `docs/lab/eng-support/` plus this feature's spec folder.
- **FR-011**: Quotes from sources MUST be under 15 words each and at most one per source per direction; no song,
  lyric or score content is reproduced.
- **FR-012**: Open-literature search MUST use only the shared throttled scholarly client, arXiv or Crossref, and MUST
  log the queries run in the theme file.

### Key Entities

- **Direction**: one proposed engineering change; fields per FR-003; belongs to one theme; has a rank score.
- **Read source**: a work with key, locator, read evidence (cache path or open-access URL) and optional short quote.
- **Code gap**: file path, line, tree commit and a one-line description of what is missing or wrong.
- **Dedup verdict**: direction id, R6 ids inspected, verdict (new / strengthens R6-xxx) and reason.
- **Rejected candidate**: candidate title, source, failed constraint check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The merged document lists at least 12 new directions, each with every FR-003 field filled (0 empty
  fields).
- **SC-002**: 100% of directions cite at least 2 distinct read sources with locators; 0 quotes of 15 words or more.
- **SC-003**: 100% of code gap references resolve to an existing file in the named tree (checked mechanically for
  every reference; the lead also opens three references to confirm the stated gap).
- **SC-004**: 100% of directions have a dedup verdict; 0 directions counted as new duplicate a Round 6 feature's
  scope; every cited R6 id exists among the 184.
- **SC-005**: 100% of acceptance tests are falsifiable (state a measurable threshold or a pass/fail observable).
- **SC-006**: 0 directions violate a constraint check; rejected candidates are listed with their failed check.
- **SC-007**: The handoff section names the top 8 directions with a task brief each.
- **SC-008**: All four theme files exist and each holds at least 4 candidate directions before the merge.

## Assumptions

- "Read" sources come from the cached PDFs (`docs/lab/pdf`, `out/paper-cache`) or open-access full text; OpenAlex is
  used only through the shared throttled client.
- Code gap references are read from the research/paper worktree tree (which tracks main) and name its commit hash;
  the paper pin 6e97dd06 may be cited instead where the gap concerns the audited build.
- RP-176 re-read files arrive in parallel; theme agents use what exists when they run and the lead re-scans at
  merge time.
- Size estimates are agent hours: S <= 1 h, M <= 3 h, L > 3 h (must be split).
- Placement is a proposal; the owner decides when Round 7 starts. "Owner decision" placement is used only for
  directions that need a product-scope choice, never as a gate on completion.
- The top-8 handoff threshold is a documented default chosen to fit about one batch of six build slots plus two
  doc-only slots.
