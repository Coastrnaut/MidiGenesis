# Contract: opportunity entry and file layout

## Theme file `docs/lab/eng-support/opportunities-<a|b|c|d>.md`

```markdown
# RP-177 opportunities, theme <X>: <theme name>

Tree read: <commit hash> (research/paper worktree)
RP-176 reread files read: <list or "none present">
Literature queries: <tool; query; date; hits kept> (one line each)

## <X>-01 <title>

- Theme: <X>
- Novelty: <vs Round 6 (nearest R6 ids) and vs literature>
- Sources:
  - <work_key> | <locator> | <read_via> | <kind> | "<quote < 15 words>" (optional)
  - <work_key> | <locator> | <read_via> | <kind>
- Code gap: `<path>:<line>` (<tree>) - <note>   (or `absent: <search>`)
- Change: <proposed change>
- Acceptance test: <observable + threshold, offline by default>
- Size: S|M|L (parts: ...)
- Placement: Round 7 backlog proposal | strengthens R6-xxx | owner decision
- Dedup: inspected R6-aaa, R6-bbb -> new | strengthens R6-xxx (<reason>)
- Constraints: C1 ok (...); C2 ok; C3 ok; C4 ok; C5 ok; C6 ok
- Risks: <...>

## Rejected candidates
| Title | Source | Failed check | Note |
```

## Merged file `docs/lab/eng-support/opportunities.md`

Sections in order: Summary (counts), Method (inputs read, rubric, dedup rule), Ranked directions (`## OPP-NN` entries
in rank order, the theme entry fields (including `Theme:`) plus `From:` and `Score:` lines), Strengthens Round 6 (table: R6 id, new
evidence, sources), Dedup table, Source table, Rejected candidates, Engineering handoff (top 8 task briefs).

Machine-checkable rules (checker): every `## OPP-NN` block has all bullet keys above plus `From` and `Score`; >= 2
source lines with a non-empty locator and distinct work keys; every quoted string < 15 words; every `R6-NNN` exists
in `docs/lab/round6/ledger-proposal.json`; every backticked `path:line` exists with at least that many lines in the
worktree; count of entries whose placement is not `strengthens` >= 12; the handoff section has 8 `Task:` lines.
