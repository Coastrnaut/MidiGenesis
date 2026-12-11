# Data model: Shadow projection and pilot

## Specs hash list (`build/docs-inputs/specs-hashes.txt`)
- One line per tracked file under `specs/`, `.specify/` and `.claude/skills/speckit-*`: `<sha256><TAB><path>`; sorted by path; paths holding `holdout` skipped.

## Projected page (`build/docs-inputs/specs-pages/<folder>.md`)
- Title: folder name and MG id; ledger status (read-only, MG-1175); one include per Markdown file in the folder, by path;
  for pilot folders, a table of FR and SC ids linking to their disposition row and `req` record (MG-1177).

## Owner amendment (`amendments/NNN.md` in this feature's folder)
- Owner's words in quotes with date and time; the output change; the planted feature folder name. Written only with the
  owner's words, never by this feature.

## Findings
- `specs-changed` (changed, added or missing file), `spec-copy` (both paths), `pilot-unapproved`.
