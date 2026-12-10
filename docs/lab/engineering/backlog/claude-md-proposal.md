# Proposed CLAUDE.md "Authoritative scope" paragraph (CR-19 (c))

**Status:** proposal only. CLAUDE.md is not changed by this branch. The new wording needs the owner's own words in
the lead session (steer.md section 4, item 3; closure item CR-19). Once approved, the same change re-pins
`tests/governance/r8/authority.json` (entry `CLAUDE-round8-scope`, which cites the current line) and the anchor of any
evidence disposition that quotes it.

## Current paragraph (first line of CLAUDE.md, unchanged)

Starts: "Authoritative scope: Owner 2026-12-09: Round 8 (`docs/lab/engineering/rounds/round8/round8-master-plan.md` on
`round8/refactor`, OD-R8-16) is the active plan ..."; it names the round plans, their id ranges and the archive.

## Proposed replacement

> Authoritative scope: Owner 2026-12-10 (steer.md section 4, "we need to move away from using the term rounds and move
> into using a traditional ever changin backlog of features"): work is one living backlog of features. Its status
> record is `.autonomy/ledger.json` (the only status record); `mg_ledger backlog` lists the open features with their
> predecessors and group and start labels, and `docs/lab/engineering/backlog.md` is the readable view, with an
> "unallocated" section for proposals that have no id yet. New work gets the next MG id only through
> `mg_ledger allocate` (dry run by default; `--apply` in the owner's allocation window) and is bound and specified
> through the Spec Kit workflow below; branches are named `feat/mg-NNNN-<slug>`. A converged feature is never
> reopened: later work gets a new id or `amendments/NNN.md`. The coverage index is
> `docs/lab/engineering/backlog/coverage-index.tsv` (lead-written). Steering: `docs/lab/engineering/steer.md`.
> History keeps its names: the ledger's round2..round8 blocks, the plans under `docs/lab/engineering/rounds/` (the
> four-digit entries in `rounds/round8/round8-plan.md`, the earlier plans in `docs/lab/engineering/autocreator.md` and
> `rounds/archive/`), frozen and dated records and the registration paths of `tools/ledger/repath.cpp`.
> Constitution: `.specify/memory/constitution.md`.

The two lines that follow the paragraph today (execution ledger, and regenerating `mg_ledger evidence` and
`mg_ledger owner-review --write` after every ledger update) stay as they are.

## Points for the owner

1. The "Round 8 ... stays on branches until the X06 closeout" clause is dropped: the 2026-12-10 13:20 amendment
   already merges round8/* into main through batch gates.
2. Other CLAUDE.md sections still use round wording in dated amendments (Round 3 Studio 2.0 rules, Round 5 freeze and
   so on). They are dated history and are left as they are; only the scope paragraph changes.
3. The governance re-pin (`tests/governance/r8/authority.json`) lands in the same commit as the CLAUDE.md change, so
   the authority check never sees one without the other.
