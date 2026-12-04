# Feature Specification: Round 6 prompt dry-run (RP-171)

**Feature Branch**: `research/paper` (research worktree; no own branch)
**Created**: 2026-12-03
**Status**: Draft
**Input**: Research ledger feature RP-171: dry-run six representative Round 6 feature prompts as the engineering agent would, record every finding, fix each in the generator, re-render, keep the validator at 0 errors and add a validator check for every finding that generalises to a template.

## Clarifications

### Session 2026-12-03

- Q: When a finding needs an owner that no Round 6 feature provides (an unmerged branch), is the fix a new feature or a lead step? → A: A new R6 feature (agent-completable, no lead or owner step), added to the generator tables.
- Q: Which checkout is the code baseline for existence checks? → A: origin/main after `git fetch` (`git show origin/main:<path>`, `git ls-tree`), never the research worktree's own copy.
- Q: Is a finding "template-wide" when it shows in one sample but the same generator text renders it in other sections? → A: Yes: any finding produced by shared generator text or a generated rule (preamble, a shared constant, a finalize step, a per-kind prompt template) is template-wide and gets a validator check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Autonomous feature agent can finish a Round 6 prompt without asking anyone (Priority: P1)

An engineering feature agent receives one `## R6-NNN` section of `docs/lab/round6/prompts.md` plus the preamble and must complete it alone. Every file, script, test, preset, CLI command and fixture it is told to use must exist on main or be marked as created by the feature or a predecessor, and nothing in it may contradict the preamble, CLAUDE.md or the constitution.

**Why this priority**: an unfinishable prompt stalls a batch slot and forces an owner or lead decision, which Round 6 forbids (every feature agent-completable).

**Independent Test**: for each of the six sampled prompts, status.md lists every named artefact with its origin (exists on origin/main, created here, created by predecessor R6-xxx) and every finding with its fix.

**Acceptance Scenarios**:

1. **Given** the six sampled sections (R6-230, R6-245, R6-066, R6-196, R6-221, R6-090), **When** each named artefact is looked up on origin/main or in the predecessor closure, **Then** every artefact is found or is marked new, and each miss is a recorded finding.
2. **Given** a finding, **When** the generator is fixed and re-rendered, **Then** the re-rendered section no longer shows the finding and status.md names the fix.
3. **Given** a prompt that consumes an output of another feature, **When** the predecessor closure is computed from ledger-proposal.json, **Then** the producing feature is in the closure; otherwise the missing edge is a finding.
4. **Given** a prompt step that needs a decision nobody owns (for example a branch merge with no owning feature), **When** dry-run, **Then** it is recorded as a finding and assigned to a feature.

### User Story 2 - Template-wide defects are caught by the validator (Priority: P2)

The research lead re-renders the plan often; a defect class found in one sampled prompt must not return in the other 172 prompts.

**Independent Test**: for each finding classed as template-wide, the validator has a check that fails on the pre-fix render and passes on the post-fix render.

**Acceptance Scenarios**:

1. **Given** a template-wide finding, **When** the validator runs on the fixed render, **Then** it reports 0 errors; **And Given** the defect is reintroduced, **When** the validator runs, **Then** the new check reports an error naming the feature.
2. **Given** a finding that is specific to one feature, **When** it is fixed, **Then** status.md says no validator check was added and why.

### Edge Cases

- A named artefact exists only on an unmerged branch (for example the prompt key-parser fix): counts as missing unless a feature owns its merge.
- An artefact is produced by a feature that is batched earlier but is not in the predecessor closure: a finding (ordering by accident is not a dependency).
- A fix changes predecessor edges: batches and counts may change; the new counts are reported.
- Untracked files of other research agents in the worktree are not touched.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The dry-run MUST cover exactly the six sections R6-230, R6-245, R6-066 (a0 studio CLI), R6-196 (T30 operator client), R6-221 (experiment E57) and R6-090.
- **FR-002**: For each section the dry-run MUST check five properties: artefact existence (on origin/main or marked new), predecessor provision, testability of acceptance with the named tools, absence of contradictions with the preamble, CLAUDE.md and the constitution, and agent-completability without asking anyone.
- **FR-003**: Every finding MUST be recorded in status.md with section, property, evidence (path or command) and the fix.
- **FR-004**: Every finding MUST be fixed in the generator under docs/lab/round6/tools/ and the outputs MUST be re-rendered with `python -I docs/lab/round6/tools/build_proposal.py`; rendered files are never hand-edited.
- **FR-005**: `python -I docs/lab/round6/tools/validate_round6.py` MUST report 0 errors after the fixes.
- **FR-006**: Each finding that generalises to a template MUST get a validator check; status.md MUST name the check.
- **FR-007**: The work MUST NOT change product code (src/, CMake, presets, tests, scripts/), create MG ids, call a provider or open the network beyond `git fetch`.
- **FR-008**: status.md MUST report the new feature, batch and experiment counts.
- **FR-009**: A finding with no owning feature MUST be fixed by giving it to an existing feature or by adding a new R6 feature; never by a lead or owner step.

### Key Entities

- **Sampled section**: one `## R6-NNN` block of prompts.md with brief, predecessors, tests and eight prompts.
- **Finding**: section, property (existence, provision, testability, contradiction, completability), evidence, class (feature-specific or template-wide), fix, validator check.

## Success Criteria *(mandatory)*

- **SC-001**: 6 of 6 sections dry-run; every finding has a fix (0 open findings).
- **SC-002**: validator reports 0 errors after the re-render.
- **SC-003**: every template-wide finding has a validator check (100%).
- **SC-004**: 0 product files changed (`git status --short` shows only docs/lab/round6/ and specs/rp-171-r6-prompt-dryrun/ changes from this feature).

## Assumptions

- origin/main after `git fetch` is the code baseline; the research worktree holds the generator.
- The a0 feature is R6-066 (plan edit and MGL apply), the T30 feature R6-196 (Python studio client), the experiment R6-221 (E57): chosen as the members with the most cross-feature inputs.
- Adding a feature, editing predecessor edges or moving engineering outputs are allowed generator fixes; MG ids are not assigned (R6 placeholders only).
- The lead commits; this feature does not commit.
