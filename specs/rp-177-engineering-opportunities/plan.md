# Implementation Plan: New engineering directions from the evidence corpus (RP-177)

**Branch**: `research/paper` (feature directory `specs/rp-177-engineering-opportunities`) | **Date**: 2026-12-04 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-177-engineering-opportunities/spec.md`

## Summary

Doc-only research analysis. Four theme agents (A-D) run in parallel, each surveying the evidence corpus (counted
works, red-team/contrary works, RP-176 re-read opportunity notes) plus open-access literature for its theme, reading
the current code for gaps and deduplicating against the frozen Round 6 proposal. Each writes
`docs/lab/eng-support/opportunities-<a|b|c|d>.md` with candidate directions in the fixed entry format
(contracts/opportunity-entry.md). The lead then merges, deduplicates across themes and against Round 6, scores with
the rubric below, writes `docs/lab/eng-support/opportunities.md` (>= 12 new directions, dedup table, source table,
rejected candidates, engineering handoff of the top 8) and checks it with a small standard-library checker
`docs/lab/eng-support/tools/check_opportunities.py` (`python -I`).

## Technical Context

**Language/Version**: Markdown deliverables; one Python 3 standard-library checker run with `python -I`.

**Primary Dependencies**: none beyond the standard library. Inputs: `docs/lab/paper/evidence-register.json`,
`docs/lab/paper/sources.json`, cached PDFs (`C:/GIT/MidiGenesis/docs/lab/pdf`, `C:/GIT/MidiGenesis/out/paper-cache`),
`docs/lab/paper/evidence/literature/redteam-*.json`, `docs/lab/paper/counterarguments.md`, `docs/lab/paper/redteam-register.json`,
`docs/lab/paper/archive/reread-audit/reread-CXX.json` (RP-176, arriving in parallel), `docs/lab/round6/ledger-proposal.json`
(184 features), `docs/lab/round6/round6-plan.md`, the product tree `src/`, `docs/`.

**Storage**: files under `docs/lab/eng-support/` and this spec folder.

**Testing**: the checker validates field completeness, source count, quote length, R6 id existence, code-path
existence and the new-direction count; `ctest --preset windows-msvc-release -R "^(governance|docs)\."` is not needed
(no governed file is touched) but the research lead may run it before merging to main.

**Target Platform**: Windows research worktree `C:/GIT/MidiGenesis/.claude/worktrees/research-paper`.

**Project Type**: research analysis (documentation).

**Performance Goals**: each theme agent finishes in one session (about 2-3 h); the checker runs in under 5 s.

**Constraints**: no product code, CMake, presets, tests, engineering specs or MG ids (FR-010); no provider spend;
OpenAlex only through the shared throttled client; quotes < 15 words; no song or lyric content.

**Scale/Scope**: >= 16 candidates (4 per theme) in, >= 12 new directions out, top 8 handed off.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Check | Result |
|---|---|---|
| I Native Windows toolchain | No build change; directions that touch the build must keep MSVC/CMake/Qt 6 | pass (constraint check C-tool in each entry) |
| II Offline deterministic core | Directions must keep the core Qt/network-free and deterministic; constraint checks C2-C4 | pass |
| III Safe optional integrations | No specialized neural music models, training, tokenizer expansion or distillation (C1); providers optional with consent (C2, C4) | pass |
| IV Verified MIDI correctness | Directions touching MIDI name a verification test in their acceptance test | pass |
| V Test-first evidence | Every direction carries a falsifiable acceptance test | pass |
| VI Honest quality | No fabricated listening; acceptance tests are measurable, metrics treated as guards; no artist imitation (C5) | pass |
| VII Provenance and privacy | Sources recorded with work key, locator, read evidence; quotes short | pass |
| Research boundary (CLAUDE.md) | Research proposes only; engineering implements after the owner starts Round 7; agent-completable (C6) | pass |

Re-check after Phase 1: pass (the contract and data model encode C1-C6 as mandatory fields).

## Design decisions

### Theme agent briefs

All four agents share: work only in the research-paper worktree; write only their theme file (and optional scratch
under the session scratchpad); do not commit; record the tree commit they read; use the entry contract; log
literature queries; at least 4 candidates; read the RP-176 reread files present at run time and list them.

- **A - symbolic generation, constraint and search**: procedural engines (`src/generators`, `src/theory`,
  `src/arrange`, `src/composer`), MGL planning (`src/mgl`), evolution/ranking (`src/evolution`). Literature leads:
  constraint programming and SAT/CP for music, quality-diversity (MAP-Elites), grammar and plan-based generation,
  Markov constraints, anytime search.
- **B - LLM agents, tool use, verification, reliability and cost**: `src/ai`, `src/mcp`, `src/orchestration`,
  `src/workspace`. Leads: tool-use agents, self-verification and critique loops, structured output, budgeted
  inference, caching, failure taxonomies, plan-then-execute vs direct generation (red-team findings on LLM
  reliability).
- **C - evaluation, metrics, listening-free validity, statistics**: `src/analysis`, metrics catalogue, Round 6
  experiment registry (`docs/lab/round6/experiments-r6.md`). Leads: metric validity, objective symbolic metrics,
  distributional comparison, sequential testing, calibration, construct validity without listening tests.
- **D - HCI, co-creation, DAW workflow, accessibility, provenance and privacy**: `src/gui`, `src/pianoroll`,
  `src/workspace_qt`, `src/timeline`, `src/export`. Leads: mixed-initiative co-creation, steerability, explanation
  and provenance displays, accessibility of music editors, DAW interoperability, privacy by design.

### Dedup method (FR-005)

1. For each candidate, extract 3-6 keywords; search `name`, `scope`, `acceptance` and `files` of all 184 features
   of `docs/lab/round6/ledger-proposal.json` (standard-library one-liner) and the matching section of
   `round6-plan.md`.
2. Read the 3 best keyword matches in full. Verdict "strengthens R6-xxx" when an R6 feature already requires the same
   observable change (Clarification 1); otherwise "new", naming the nearest R6 id(s) inspected.
3. Partly covered candidates are split into a strengthens entry and a new entry.
4. The lead repeats step 1-2 for every merged direction and across themes (cross-theme duplicates merged, sources
   unioned).

### Ranking rubric (FR-007)

Each new direction is scored 0-3 on five criteria; weighted sum out of 3.0:

| Criterion | Weight | 0 | 1 | 2 | 3 |
|---|---|---|---|---|---|
| Evidence strength | 0.30 | <2 read sources | 2 read sources, indirect | >=2 read, >=1 direct empirical result | >=3 read incl. counted or red-team work with direct result |
| Novelty (vs Round 6 and literature) | 0.20 | duplicate | small extension of R6 | new to the plan, known in literature | new to plan and not found as an implemented tool in the read literature |
| User value | 0.20 | none visible | developer-only | improves song/album output or reliability measurably | addresses a paper limitation or red-team finding directly |
| Feasibility | 0.15 | breaks a constraint | L, needs split into >3 parts | M or L in <= 3 parts | S or M, existing seams |
| Testability | 0.15 | no falsifiable test | test needs paid run | offline test with threshold | offline deterministic test with threshold and fixture |

Ties: evidence strength, then smaller size, then id (Clarification 4). Scores are computed by the lead with one
line of justification per criterion.

### Placement rules

- "Round 7 backlog proposal": new, constraint-clean, agent-completable.
- "Strengthens R6-xxx": covered by Round 6; new evidence only.
- "Owner decision": a product-scope choice (for example a new UI mode) is needed; completion still needs no owner
  gate once chosen.

### Handoff format (FR-009)

For each of the top 8: `Task: <title>`; Finding (2 sentences); Evidence (work_key + locator list, code file:line);
Proposed change; Acceptance test; Size; Suggested placement (Round 7 backlog). The block is ready to paste into the
message the research lead sends to the engineering session.

## Project Structure

### Documentation (this feature)

```text
specs/rp-177-engineering-opportunities/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/opportunity-entry.md
├── checklists/
└── tasks.md            # /speckit-tasks
```

### Deliverables (repository root)

```text
docs/lab/eng-support/
├── opportunities-a.md   # theme A agent
├── opportunities-b.md   # theme B agent
├── opportunities-c.md   # theme C agent
├── opportunities-d.md   # theme D agent
├── opportunities.md     # lead merge: ranked directions, dedup, sources, rejected, handoff
└── tools/check_opportunities.py   # standard-library checker, python -I
```

**Structure Decision**: deliverables sit beside the other engineering-support research write-ups in
`docs/lab/eng-support/`; no product file changes.

## Complexity Tracking

No constitution violations to justify.
