# Proposed status per item (lane C, 2026-12-12; research proposes, the ledger owner records)

| Item | Proposed | Reason and evidence |
|---|---|---|
| RP-195 | partial (keep pending) | Wave 4 rewords 15 more living docs (wave-4.md, 8b3b99ccb / b34fca1c4). Blocker still open: engineering's backlog view merge (`mg_ledger backlog --write`). FB placement rule untouched (findings-backlog.md not in this wave). |
| RP-233 | partial (keep pending) | Inventory and allow-list exist on main (history-words/, waves 1-3); this wave adds the measured counts. Gaps for acceptance: allow-list lacks rows for "round-level" (frozen decision-rule term), "rounds onto" (other meaning) and `--rounds` (product option); the recount command is the C++ check, not runnable in this lane. |
| RP-234 | pending (proposal written) | rename-proposal.md: 16 paths with reader counts; 1 recommended rename (round6/power-recheck.md) needing engineering's B26 in the same gated change; 12 paths cannot move. |
| RP-235 | partial (keep pending) | Live research-owned count 36666 -> 36583 (research/paper base) and 18074 -> 17991 (main base). Not zero; remaining lines are records, ids and kept terms. Research Python not touched (scripts/ out of scope here). |
| RP-236 | draft | claude-md-draft.md; CLAUDE.md untouched. Needs the lead session to confirm with the owner's words before a CLAUDE.md-only commit. |
| RP-237 | pending (proposal written) | history-area-proposal.md: 6 movable records, 6 not movable with reasons; blocked by RP-234 and engineering B26/B27. |
| RP-303 | pass (proposed) | Acceptance "placement cells as backlog items ..., past cycles in past tense, fixed labels and paths unchanged": wave 4 replaced 12 "Placement: Round 7 backlog proposal" cells with "feature backlog proposal" and kept every label and path (token check in wave-4.md). The terminology line exists from wave 3 (findings-backlog.md). If the ledger owner reads RP-303 as covering every research doc, keep partial. |

Owner question (non-blocking): may the frozen decision-rule term "round level" (RL-1) stay as a kept name, added to the
research allow-list by engineering, rather than being reworded in the paper drafts?
