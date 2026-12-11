# Data model: RP-227

- **Python site row** (`python-sites.tsv`): path, line, call (or "import only"), owner_area (scripts/experiments or
  docs/lab), disposition (replace, engineering-owned, port-list, frozen kept), route.
- **Doc pattern row** (`doc-patterns.tsv`): path, line, command_kind, rp189_owner, rp189_class, disposition, route.
- **Replacement entry** (README): row reference, purpose in words, replacement in words, planted pass input, planted
  fail input, blocker, state (planned, blocked, done).

Header lines of both tables name the commit. No pattern text appears in any field.
