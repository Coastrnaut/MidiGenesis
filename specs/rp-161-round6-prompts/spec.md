# Feature Specification: RP-161 Round 6 agent prompts

**Feature Branch**: `claude/research-round6-plan-582249` (research ledger feature RP-161; no new branch)

**Created**: 2026-12-03

**Status**: Draft

**Input**: "prompts/R6-NNN.md: one agent brief per feature, ready for engineering: goal, files and area, the paper claim it serves, preregistered hypothesis and analysis, acceptance tests (ctest -R ...), data and fixtures, what counts as a null result, and the rule to run all eight Spec Kit skills." Owner 2026-12-03: "the planning documents should have speckit prompts for all 8 skills for each feature."

## Clarifications

### Session 2026-12-03

Resolved autonomously with documented defaults.

- Q: How are the eight prompts formatted? → A: One '### N. /speckit-<skill>' heading per skill (the anchor the ledger points to), each followed by one fenced text block starting with the skill command and the R6 ID.
- Q: Who drafts the files? → A: Helpers draft from the ledger proposal, inventory and preregistration; the lead validates structure with a script and spot-reads content.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A feature agent starts work from one file (Priority: P1)

An engineering agent opens `prompts/R6-NNN.md`, reads the brief and pastes eight prompts in order: /speckit-specify,
/speckit-clarify, /speckit-plan, /speckit-checklist, /speckit-tasks, /speckit-analyze, /speckit-implement,
/speckit-converge.

**Independent Test**: each file has the brief sections and exactly eight fenced prompts, one per skill, in order.

**Acceptance Scenarios**:

1. **Given** any prompt file, **When** a validator scans it, **Then** it finds the brief headings and eight prompts
   starting with the eight skill commands in order.
2. **Given** the /speckit-specify prompt, **When** read alone, **Then** it states goal, paper claim served, scope,
   users and constraints.
3. **Given** the /speckit-implement prompt, **When** read, **Then** it names Release and core-release presets, `-j 8`,
   below-normal priority, and no Debug core build.

---

### User Story 2 - Reviewer checks scientific content (Priority: P2)

**Independent Test**: experiment features state the hypothesis, primary metric, analysis, stopping rule and null
result, matching the experiment's entry in `experiments-r6.md`.

### Edge Cases

- Build-only features without an experiment: the hypothesis is the acceptance behaviour; null result = "behaviour not
  achieved"; they still name the claim served.
- Capped features: prompts state "no paid call until the owner sets a cap; mock arm first".
- Research-only features: implement prompt uses Python checks and `ctest -R "^(governance|docs)\."` only.

## Requirements *(mandatory)*

- **FR-001**: One file per ledger-proposal feature, named by its R6 ID.
- **FR-002**: Brief sections: Goal; Paper claims served; Files and area; Preregistered hypothesis and analysis (or
  acceptance behaviour); Acceptance tests (`ctest -R` names); Data and fixtures; Null result; Constraints.
- **FR-003**: Eight prompts in order with the content the owner listed per skill (specify: goal, claim, scope, users,
  constraints; clarify: open questions with default answers; plan: architecture, files, Qt-free core boundary, data,
  experiment design and analysis; checklist: scientific validity, measurement, reproducibility, privacy/offline,
  accessibility where relevant; tasks: breakdown, test-first, ctest names; analyze: cross-artifact checks including
  preregistration vs analysis; implement: guidance, presets, -j 8, no Debug core; converge: done criteria, evidence
  files, feedback to the paper claim, null-result handling).
- **FR-004**: Prompts MUST include the checklist rule (tick and fix checklists before analyze; 0 unchecked at merge).
- **FR-005**: Prompts MUST NOT contain AI attribution lines or forbidden quality-gate terms.
- **FR-006**: Experiment prompts MUST state baselines and ablations, fixed seeds, pinned binaries and manifests, that metrics are diagnostics (no listening, no participants), that null and contrary results are reported, and the offline default with no paid call before an owner cap and no silent provider fallback.

## Success Criteria *(mandatory)*

- **SC-001**: a validator reports N files for N features, each with 8 prompts in order and all brief sections.
- **SC-002**: quality-gate scan clean.

## Assumptions

- Research writes the prompts only; engineering runs them after the owner starts Round 6.

- Prompts are drafted by helpers from the ledger proposal and inventory and checked by the lead's validator.
