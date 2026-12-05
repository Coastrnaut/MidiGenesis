# Data model: Simple public docs layout (RP-186)

- **Page** (path at base, path after, decision: keep | move | merge-into | keep-generated | keep-fixed-path, lines
  before, lines after). Validation: decision `move`/`merge-into` → path after under `docs/lab/reference/` or
  `docs/lab/process/` and git shows a rename; `keep` trimmed → lab copy exists.
- **Link** (source page, raw target, resolved base target, anchor, new target). Validation: new target exists; anchor
  exists in new target when the source is a public page.
- **Check string** (checker, string or rule, required location, actual location). Validation: string found at the
  actual location; location listed in the follow-up.
- **Reference** (file, base line, old path, new path, kind, slot A|B). Validation: every grep hit on the base for an
  old path outside historical records appears once.

State: Page base → moved/copied (commit group 2/3) → public page rewritten (group 4/5) → verified.
