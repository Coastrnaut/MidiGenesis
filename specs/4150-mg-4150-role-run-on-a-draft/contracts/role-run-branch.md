# Contract: studio role run --branch (MG-4150)

`studio role run ROLE --task TEXT --provider mock:FILE|replay:FILE [--branch NAME] [--events] [--dry-run] --project DIR`

- `--branch NAME`: the role's tools read NAME's head (default main). Unknown NAME: `studio.usage.role_branch`, exit 2, before any
  provider call; nothing staged.
- Answer: adds `read` always and `draft_note` for proposing roles on a draft (see data-model.md); warnings carry the same note.
- Events: `read_from` on tool events whose result names it.
- Catalog: param `branch` {"type": "string", "minLength": 1, "maxLength": 128}; output `read`, `draft_note`.
