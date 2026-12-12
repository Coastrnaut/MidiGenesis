# Implementation Plan: RP-239 Role agents versus a budget-matched single agent

**Branch**: `research/rp-239` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/rp-239-roles-vs-single-agent/spec.md`

## Summary

Scope (2026-12-12): RP-331 (34 rows, roles versus a budget-matched single agent) and RP-332 (7 rows, gatekeeping and
per-role budgets), the children of the superseded RP-239; one row dropped by the split.

Give each of the 42 rows of docs/lab/paper/findings/RP-239.tsv one outcome with evidence, in
docs/lab/paper/findings/RP-239-outcomes.tsv. The analysis has three parts, as the ledger entry asks: (1) a matched-budget
comparison design checked against how roles, budgets and the reviewer really work in the product (read-only reading of
src/ and include/); (2) a check of the contrary literature already recorded in the repository; (3) owner questions for
any arm that needs a paid run or machine time. Distil the rows into a rules file docs/lab/paper/rules/RP-239-roles-vs-single-agent.md
and write status.md.

## Technical Context

**Language/Version**: none (plain text records: TSV and Markdown)

**Primary Dependencies**: git (read blobs and commit), read-only access to src/, include/, docs/lab/paper/, and
C:/GIT/MidiGenesis-out (recorded results)

**Storage**: files in the worktree

**Testing**: a short shell check: row_key sets match, outcome words valid, evidence non-empty, rules file under 8 KB
with 5-25 rules

**Target Platform**: Windows worktree C:/GIT/MidiGenesis/.claude/worktrees/rp-239

**Project Type**: research record

**Performance Goals**: n/a

**Constraints**: no builds, ctest, product binaries, paid or network calls; holdout never touched; edits only in the
spec folder, the outcomes file and the rules file

**Scale/Scope**: 42 findings rows; 2 owner questions expected; 2 proposed asks expected

## Constitution Check

- I Native toolchains: no build; nothing affected. PASS
- II Local-first offline core: no provider calls; the proposed asks keep the core Qt-free and offline (mock-provider
  tests only). PASS
- V Test-first, evidence-backed: every outcome names evidence; proposed asks carry acceptance tests. PASS
- VI Honest, no unsupported claims: no role benefit is claimed; owner rows stay open; literature is labelled by domain
  (text and code, not music). PASS
- VII Provenance: sources cited by path and line; no copied text over 15 words. PASS

Post-design re-check: PASS (no new violations).

## Project Structure

### Documentation (this feature)

```text
specs/rp-239-roles-vs-single-agent/
├── spec.md
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── tasks.md
├── status.md
└── checklists/
docs/lab/paper/findings/RP-239-outcomes.tsv     (off main)
docs/lab/paper/rules/RP-239-roles-vs-single-agent.md   (to main)
```

### Source Code (repository root)

None. No source code is changed. Contracts are skipped: the record exposes no interface.

**Structure Decision**: Research record only; outputs are the three files above.

## Complexity Tracking

None.
