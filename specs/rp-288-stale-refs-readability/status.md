# Status: cleanup lane D (RP-288, RP-291, RP-225, RP-325, RP-326, RP-226, RP-708, RP-330)

2026-12-12 (EST), research lane agent, local branch research/clean-d from 130dbf97c (not pushed). Outputs in
`docs/lab/research-review-audit/lane-d/`. The ledger is not edited here; the statuses below are proposals for the
research lead.

## Quickstart results

1. Protected paths unchanged: `git diff --stat 130dbf97c` over the ledger, CLAUDE.md, tools, scripts, src, tests,
   `docs/lab/owner`, the frozen prompts and experiments text, deviations, preregistration, decision rules and
   `.specify`: empty. Pass.
2. Every fixed path exists on `origin/main` (8 lines in 6 reference pages, 2 noted in the production map). Pass.
3. `b104-make-tsv.py` before and after: printed lines and written table byte-identical; committed table restored.
   Pass.
4. Eight engineering asks, each with file:line, change and acceptance. Pass.
5. `git diff --name-status 130dbf97c`: 16 added, 8 modified, 0 renamed or deleted. Pass.
6. This file. Pass.

## Proposed status per item

| Item | Proposed status | Evidence | What is left |
|---|---|---|---|
| RP-288 | done | `lane-d/stale-refs.tsv`, `README.md`; living pages fixed, records byte-identical to 130dbf97c | ask LD-03 (owner page) and LD-04 (engineering docs and comments) |
| RP-291 | done | `lane-d/commit-ids.md`: every commit id in research frozen text is on main; nothing to re-point or re-hash | ask LD-07: engineering may delete its external map |
| RP-225 | pending (partial) | `lane-d/python-readability.md`: b104 edited and proven identical; other eligible scripts listed with reasons | b56 after the T6 hash checks (A9, B12, D3); b95 after the O, RR and T1b checks |
| RP-325 | pending | census reused (110 files); one byte-identical rewrite | citations.py fallback is engineering's (LD-01); deletions wait for C++ replacements |
| RP-326 | pending (partial) | 4 of 16 research regex calls replaced; every site and the one research doc pattern has a disposition; counts in words first | b104's 9 parsing calls (retire after X06) and b56's 3 (after T6) |
| RP-226 | done (findings handed over) | `lane-d/experiments-readability.tsv` (58 files) and ask LD-02 | engineering's MG-1170 |
| RP-708 | pending (proposal ready) | `lane-d/offline-song-index.md`: 12 folders, 33,325 `.mid`, readers counted, layout proposed | ask LD-06: write the 12 indexes in the results repository |
| RP-330 | pending (move list ready) | `lane-d/history-move-list.tsv`: 539 records recounted, 227 can move, 175 locator-only, 136 stay, 1 blocked | owner ruling on rev-pinned locators; the move change itself (RP-237 procedure); LD-08 |

## Lead decisions (reversible, recorded under the autonomy rule)

- `docs/lab/reference/**` treated as research-owned living pages (under `docs/lab`, outside engineering); only free-text
  cells edited after checking every product check that reads them.
- b56 and b95 not edited while their study checks are open (RP-225's blockers kept).
- Records named only by the paper ledger's `split.src` legend or idea-inventory JSON kept as "stays" pending an owner
  ruling, because the RP-330 acceptance lists ledger citations as blocking.
