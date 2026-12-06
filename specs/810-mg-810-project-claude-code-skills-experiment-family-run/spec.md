# Feature Specification: Project Claude Code skills: experiment-family runbooks

**Feature Branch**: `feat/mg-752-877-client-runbooks` (group branch: MG-752, MG-810, MG-814, MG-807, MG-822, MG-877)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-810 (R6-187): three project skills beside the speckit-* skills (r6-plan-experiment,
r6-run-experiment with one runbook per experiment family, r6-replay-verify), usable from the Claude desktop app (Code
tab) or a terminal session on the research worktree with no flag, hook or settings change, plus a governance check of
the commands, entries, family coverage and skill hashes." Scope and acceptance: ledger entry MG-810 and
docs/lab/round6/prompts.md#r6-187.

Predecessors: MG-786 (the R6-076 evidence registry and pipeline; pre-built on main, not yet passed), MG-729 (operator
wrapper), MG-740 (agent-free replay), MG-651, MG-652; MG-752 (studio client, same branch) is a sibling.

## Clarifications

### Session 2026-12-06

Autonomous run: answers from docs/lab/round6/prompts.md#r6-187, reversible lead decisions.

- Q: How are the skills laid out? → A: As the speckit-* skills: one folder per skill with YAML frontmatter and a Markdown body; the family runbooks are supporting files in r6-run-experiment/families/.
- Q: Who may invoke the skills? → A: Both the model and the person (`/r6-run-experiment E-NN`); the skills never ask the agent to judge a result, only to report hashes and outcomes as the runner wrote them.
- Q: How do the skills relate to the studio CLI cookbook? → A: The cookbook (docs/lab/reference/cli/cookbook-experiments.md) teaches studio commands; the skills call the wrapper and link the cookbook for background only.
- Q: Does operator evidence involve spending or going online? → A: No: the wrapper and client offer providers only as offline, mock or replay forms and have no verb that records consent, raises a budget or opens a non-loopback connection; an operator trail is cited only when every recorded provider call used a mock or replay arm. A paid or live-local operator run is an optional extension outside pass (new owner cap).
- Q: Does this feature contact a provider or change offline behaviour? → A: No: offline only, zero outbound connections, 0 USD; the mock arm is a pipeline check.
- Q: Where do the families come from, given the registry has no family field? → A: From the runbook files themselves (seven families: recorded-llm-plans, pipeline-provenance, plan-adherence, production-album, tool-safety, metric-validity, critique-theory-mgl); coverage is checked against the registry's offline entries at check time.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A session runs one experiment from its family runbook (Priority: P1)

A research session (Claude desktop app, Code tab, or a terminal `claude` session in the research worktree) invokes
`/r6-run-experiment E-NN`. The skill finds the family runbook that names the entry, plans it, runs it, verifies the
transcript chain, replays it agent-free and reports the hashes and outcomes exactly as the runner and the wrapper wrote
them, stopping at the operator guide's stop rules.

**Why this priority**: it is the procedure C20-R3 needs (a complete, runnable procedure for each family in the repo).

**Independent Test**: `governance.r6_operator_skills_commands`, `governance.r6_operator_skills_cover`.

**Acceptance Scenarios**:

1. **Given** the evidence registry, **When** its offline entries are compared with the family runbooks, **Then** every
   offline entry is named by exactly one runbook and every entry a runbook names is in the registry and the frozen
   entry list.
2. **Given** every command line in the three skills and the runbooks, **When** each is parsed, **Then** each is an
   existing wrapper verb with known options or a catalogued studio command whose arguments pass the command's closed
   schema.
3. **Given** a runbook, **When** a session reads it, **Then** it names the family's entries, the plan command, the
   expected exit codes and what to report.

---

### User Story 2 - Plan only and replay only (Priority: P2)

`/r6-plan-experiment E-NN` runs only the plan step, shows the plan table and stops. `/r6-replay-verify <session>`
verifies and replays a recorded transcript with no further action.

**Independent Test**: `governance.r6_operator_skills_commands`.

**Acceptance Scenarios**:

1. **Given** r6-plan-experiment, **When** it is read, **Then** its only commands are the plan and status verbs, and it
   says to stop after showing the plan.
2. **Given** r6-replay-verify, **When** it is read, **Then** its only commands are verify and replay.

---

### User Story 3 - The procedure is part of the record (Priority: P2)

The skills a session used are hashed into every operator transcript header (C20-R4); a runbook under `families/` is
covered through the sha256 list in its skill's SKILL.md.

**Independent Test**: `governance.r6_operator_skills_lint`.

**Acceptance Scenarios**:

1. **Given** the r6-* skills, **When** the lint runs, **Then** each SKILL.md has YAML frontmatter with exactly `name`
   (equal to its folder) and `description`, declares no hook and no tool restriction, and the family table in
   r6-run-experiment/SKILL.md lists every families/*.md file with its current sha256.
2. **Given** a recorded operator session, **When** its header is compared with the skill files, **Then** the recorded
   skill paths and sha256 equal the files on disk.
3. **Given** a planted family file whose content changed without its listed sha256, a skill with an extra frontmatter
   key, an unknown command, an unregistered entry and an uncovered entry, **When** the checks run on planted copies,
   **Then** each is reported.

### Edge Cases

- A new registry entry with no runbook: `governance.r6_operator_skills_cover` fails naming the entry.
- An entry named by two runbooks: the cover check fails naming both.
- A runbook command with a placeholder (`<bin>`, `<session>`): placeholders are written in angle brackets and replaced
  with fixed sample values before parsing.
- No built studio host: the studio-line part of the commands check and the header part of the lint print a skip line;
  every other check runs.
- MG-786's registry is a pre-build: the cover check reads whatever registry is on the branch at run time; a frozen-build
  run after MG-769 needs no change here (divergence note).
- The skills never ask the agent to judge a result; they report hashes and outcomes as written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Three skills MUST exist beside the speckit-* skills: `.claude/skills/r6-plan-experiment/SKILL.md`,
  `.claude/skills/r6-run-experiment/SKILL.md` (with `families/<family>.md` runbooks) and
  `.claude/skills/r6-replay-verify/SKILL.md`.
- **FR-002**: Skill frontmatter MUST hold only `name` and `description`; no skill declares a hook or a tool restriction,
  and none needs a command-line flag or a `.claude/` settings change.
- **FR-003**: Each runbook MUST name its family's entries, the plan command, the expected exit codes and what to report;
  the family list is the set of runbook files, and the entries to cover are read from the registry at check time (no
  fixed range of entry ids).
- **FR-004**: r6-run-experiment MUST state the operator guide's stop rules (operator-contract.md section 7): stop and
  report on an exit code outside the plan's expected set, an outcome `step_unexpected_exit`, `chain_broken` or
  `replay_mismatch`, or any replay mismatch; never retry with changed arguments, never resend an uncertain request and
  never switch to another provider; report only recorded values (hashes, outcomes, steps).
- **FR-005**: `governance.r6_operator_skills_commands` MUST check every command line (each line of a fenced `sh`
  block in a SKILL.md or runbook, with `<...>` placeholders replaced by fixed sample values) against the wrapper verb
  table and the live studio catalog (closed schema), and every entry id named anywhere in the skills against the
  registry and the frozen entry list. Without a built midigenesis_ws the studio lines are skipped with a printed
  `skip: midigenesis_ws not built` line and the wrapper and entry checks still run.
- **FR-006**: `governance.r6_operator_skills_cover` MUST check that every offline registry entry is covered by exactly
  one runbook.
- **FR-007**: `governance.r6_operator_skills_lint` MUST check frontmatter, the families sha256 table and, with a built
  studio host, that a recorded transcript header lists the r6-* skills with their on-disk sha256.
- **FR-008**: Offline only: the skills use only offline, `mock` or `replay` providers, record no consent, raise no
  budget and need no network; 0 USD. No product code change.
- **FR-009**: The skills MUST link the cookbook for background only and MUST NOT ask the agent to judge a result.

### Key Entities

- **Skill**: folder under .claude/skills/r6-*, SKILL.md with name and description.
- **Family runbook**: `families/<family>.md`: entries, plan command, expected exits, what to report.
- **Families table**: in r6-run-experiment/SKILL.md: family file and sha256.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of offline registry entries are covered by exactly one runbook (42 of 42 at the time of writing).
- **SC-002**: 100% of command lines in the skills parse as existing verbs or schema-valid catalogued commands.
- **SC-003**: 5 of 5 planted defects (stale family hash, extra frontmatter key, unknown command, unregistered entry,
  uncovered entry) are reported.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(governance\.r6_operator_skills_lint|governance\.r6_operator_skills_commands|governance\.r6_operator_skills_cover)$"` passes.

## Assumptions

- The R6-076 registry is `scripts/experiments/evidence_registry.json` (MG-786); an offline entry is one whose `cost`
  field is `offline`; its entries carry no family field, so the families are defined by the runbooks (reversible lead
  decision).
- `op.py` in the plan entry is the wrapper `python -I scripts/experiments/studio.py op` (owner rename 2026-12-05).
- The cookbook moved to docs/lab/reference/cli/cookbook-experiments.md; runbooks link it for background only.
- The evidence file `.autonomy/evidence/MG-810/operator-skills.txt` is written by the lead at gate time (agents never
  commit .autonomy/evidence).
