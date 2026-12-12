# Brief: split one RP findings record into question-sized research-ledger items

Owner 2026-12-12, via the PM: "split up the findings into many new research ledger features, we will allocate them
that way on main so theres no extra files or anything that has to survive the cleanup".

## Input

`docs/lab/paper/findings/RP-NNN.tsv` in C:/GIT/MidiGenesis/.claude/worktrees/research-paper (read only). Columns:
row_key, reader, source_path, lines, summary, subtype, rationale, reopen_if, analysis_question, would_change_if.
The parent's ledger entry is in docs/lab/paper/ledger.json.

## Task

1. Read every row.
2. Group the rows by the research question each one really asks. Aim for groups of 20-60 rows; a smaller group is
   fine when the question is distinct. No row may be in two groups, and none may be left out.
3. For each group, write a question a researcher can answer, a scope and a measurable acceptance, in plain English.
   - Acceptance follows the parent: every row ends closed, proposed (MG ask with evidence), reopened or owner.
   - Name the further analysis: re-read against run evidence, a literature check, an offline measurement, or an
     owner ruling.
   - Owner-only matters (spend, paid runs, holdout, frozen records, licences) are stated as owner questions and
     never resolved.

## Output

Write to C:/GIT/MidiGenesis/.claude/worktrees/research-paper/docs/lab/idea-inventory/rp-split/. Write to disk as you
go and run no git commands; the lead researcher commits.

`RP-NNN-groups.tsv` has one line per group:
`group  title  question  scope  acceptance  further_analysis  rows`
- `group` runs g01, g02, …
- `title` is at most 80 characters.
- `question`, `scope` and `acceptance` are each at most 400 characters.
- `rows` is the count.

`RP-NNN-map.tsv` has one line per findings row, in the table's order:
`row_key  group  alias  line`
- `alias` is the last `:`-separated part of row_key (for example R-IDEA-4131).
- `line` is a one-line restatement of the finding, at most 100 characters. Write it in your own words, not copied
  text, and include no tabs.

## Checks before reporting

- The map has exactly as many lines as the table, each row_key exactly once.
- Every group's `rows` value matches its map lines.

## Rules

- Holdout: never touch out/r6-holdout, the holdout backup, MidiGenesis-out/holdout or
  docs/lab/engineering/protocol/prompts/holdout.json. Prune "holdout" in every search.
- Never open steer.md, codex-wave-*/codex-exchange-* TSVs or docs/lab/owner/**.
- No edits outside your two output files. No builds, no network and no sub-agents.
- Avoid the words "round" and "R6"/"R7" in your text; write "cycle".

## Final report (under 100 words)

Give the group count, the size range, the total rows (must equal the table) and anything unclear.
