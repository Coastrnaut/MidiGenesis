# Data model: MG-575 AI composer guide

## Guide (docs/guides/ai-composer.md)

Required `##` sections, in order:

1. `## Local or cloud` - comparison table: rows Offline, Local server on this computer, Claude, Approved server on
   another computer; columns Where requests go, Asked first, Money, Kept by the receiver, When it fails, Saved by
   MidiGenesis.
2. `## Two composer surfaces` - legacy composer session panel versus durable song session (workspace project).
3. `## Modes` - guided, collaborative, autonomous; run policy.
4. `## Routing roles to providers` - precedence, offline-only roles, no substitution, curated tools.
5. `## Task map` - stages and roles.
6. `## Consent`
7. `## Cost`
8. `## What is saved and when` - table: Moment | What is stored | What you see.
9. `## Interrupted work`
10. `## What real runs have shown`
11. `## Limitations`
12. `## Related guides`
13. `## Source facts`

## Source fact (one row of `## Source facts`)

| Field | Rule |
|---|---|
| Claim | free text, non-empty |
| File | backticked repository-relative path; must exist |
| Symbol | backticked literal; must occur in File |
| Test | backticked CTest name or `file::function`; must resolve |
| Code | backticked string code or `-`; must be a double-quoted literal in `src/` or `include/` |

Validation: at least 30 rows for ai-composer; every required code of the guide (spec "Error states") appears in the
Code column.

## Finding (checker output)

`ERROR <guide>:<line> <class>: <detail>` with class one of `section`, `facts`, `file`, `symbol`, `test`, `code`,
`required-code`, `path`, `link`, `adr`, `claim`, `secret`, `wording`.
