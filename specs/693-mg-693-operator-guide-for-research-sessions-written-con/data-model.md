# Data model: MG-693

## Operator guide (docs/lab/engineering/rounds/round6/operator/operator-contract.md)
- Required topic headings (level 2, exact text prefix): `## 1. Offline providers only`, `## 2. Where work goes`,
  `## 3. Record every call through the client`, `## 4. Scaffold and freeze before the first run`,
  `## 5. Show the plan, then run`, `## 6. Verify, replay and report`, `## 7. Stop rule`.
- No-guard statement: a line containing `No safety guard is used`.
- Command table under `## Commands this guide names` (see contracts/guide-command-table.md).

## Command row
| Field | Values |
|---|---|
| kind | `op.py verb`, `studio command`, `skill`, `file` |
| name | verb (`plan`), studio command without `studio ` (`provider select`), skill dir name, repo-relative path |
| status | `exists` or `planned: MG-NNN` |
| source | informational text |

Validation: name unique per kind; status matches regex `^(exists|planned: MG-[0-9]+[a-z]?)$`.

## Sources resolved by kind
| kind | found when |
|---|---|
| op.py verb | docs/lab/engineering/rounds/round6/operator/op-cli.md exists and contains a heading or table cell `` `<verb>` `` |
| studio command | docs/lab/reference/cli/command-catalog.md has a line `## studio <name>` |
| skill | `.claude/skills/<name>/SKILL.md` exists |
| file | `<path>` exists in the repository |
