# Research: RP-177 engineering directions

## R1 Theme split

- Decision: four themes A-D (symbolic generation/search; LLM agents/tools/verification/cost; evaluation/metrics/
  statistics; HCI/co-creation/DAW/accessibility/provenance/privacy).
- Rationale: maps onto disjoint source subsystems (`src/generators|theory|evolution|mgl`, `src/ai|mcp|orchestration`,
  `src/analysis` + experiment registry, `src/gui|pianoroll|export|workspace_qt`) and onto the paper's claim clusters,
  so agents work in parallel without shared files.
- Alternatives: one agent per paper claim (20 agents, heavy overlap); one agent for all (slow, shallow).

## R2 What counts as read

- Decision: full text opened from a cached PDF or an open-access copy; abstracts do not count; RP-176 notes count
  only via the re-read work.
- Rationale: matches the paper's counted-link standard and the source-register rules.
- Alternatives: allow abstracts for open literature (rejected: weaker than the corpus standard).

## R3 Dedup criterion

- Decision: "same observable change" test against R6 name/scope/acceptance/files (Clarification 1).
- Rationale: subsystem overlap is too coarse (almost every direction touches a subsystem R6 touches).
- Alternatives: embedding similarity (rejected: no models; keyword search plus reading is sufficient for 184 items).

## R4 Ranking rubric

- Decision: five criteria, 0-3 anchors, weights 0.30/0.20/0.20/0.15/0.15 (plan).
- Rationale: evidence first (paper standard), novelty and user value next; feasibility and testability guard
  schedulability.
- Alternatives: unweighted sum (rejected: overweights easy, low-evidence items).

## R5 Size and split

- Decision: S <= 1 h, M <= 3 h, L > 3 h must list parts of <= 3 h each (owner cycle-time rule 7).

## R6 Code tree

- Decision: gap references read from the research/paper worktree at its HEAD commit (recorded); pin f30c9b8d allowed
  when named.
- Rationale: the worktree tracks main; the main checkout is shared and must not be touched.

## R7 Literature access

- Decision: OpenAlex only through the shared throttled client (`oa.py` in the lead's scratchpad); arXiv and Crossref
  directly; Semantic Scholar not used (blocked). Queries logged in each theme file.

## R8 Checker

- Decision: `docs/lab/eng-support/tools/check_opportunities.py`, standard library, `python -I`, exit 0/1, checks the
  contract fields, >= 2 sources with locators, quote word count < 15, R6 ids exist in the proposal, code paths exist,
  >= 12 new directions, handoff of 8.
- Rationale: makes SC-001..SC-008 mechanically checkable; research may write measuring scripts under docs/lab.
