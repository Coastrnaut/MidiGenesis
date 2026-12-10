# Implementation Plan: B2 money-safety independent ST/RT proof (RP-202)

**Branch**: `research/paper` (worktree, no feature branch) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/rp-202-b2-money-safety-independent/spec.md`

## Summary

Write the ST proof (numbered lemmas with premises and file:line cites) that the money rules of design v6.5 §13 and steer
§9 keep kappa(S + H) + R <= Cap per pot and the total <= 400,000,000 micro-USD, under named premises, with an RT section
left for a non-writer. Write the fixture review table (ten steer §9 classes, §21 item 3 fixtures mapped) with every row
OPEN until the lead's logs land. Handoffs to the lead (fixtures per lemma) and to RP-190 (premises not stated in v6.5).

## Technical Context

**Language/Version**: Markdown text only (no scripts)
**Primary Dependencies**: read-only sources: design v6.5 (f8ed5578f), steer.md at 844e3741f (`git show`), b98 part 3
(673d6cf73), b113 §6 (0be704f28)
**Storage**: `docs/lab/research-review-audit/rp-202/` and this spec folder
**Testing**: quickstart.md counts (lemmas with cites, classes mapped, rows OPEN)
**Target Platform**: Windows 11 research worktree
**Project Type**: research proof and review record
**Performance Goals**: none
**Constraints**: outcome-blind; no builds, binaries, sends; no edits to design v6.x, frozen, product or MG files; the
writer records no RT verdict and no fixture PASS
**Scale/Scope**: about 12 lemmas, 10 fixture classes, about 30 mapped §21 item 3 fixtures

## Constitution Check

- I-IV: no product change. PASS
- V: every closure needs a committed log and a non-writer verdict; the proof names the fixture for each lemma. PASS
- VI: the proof is conditional on stated premises; unmet premises are listed, not assumed away. PASS
- VII: no secrets (no key values, no account data), no run output. PASS
- Constitution III money rules (rate/cost budgets, no silent fallback, no automatic resend): the proof's lemmas on held
  requests and 429 restate them; no conflict. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/rp-202-b2-money-safety-independent/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/proof-and-table.md
├── handoff-engineering.md
├── handoff-rp190.md
├── checklists/
└── tasks.md
```

### Research deliverables

```text
docs/lab/research-review-audit/rp-202/
├── st-money-proof.md        # ST proof + RT section (RT cells for a non-writer)
└── fixture-review.md        # ten classes + mapped §21 item 3 fixtures, all OPEN
```

## Complexity Tracking

No violations.
