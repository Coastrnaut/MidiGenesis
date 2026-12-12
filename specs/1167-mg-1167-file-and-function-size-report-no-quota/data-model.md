# Data model: MG-1167

- **SizeReport**: header (`commit`), totals table (`area | files | lines | code lines | functions`), longest files
  (`rank | path | lines | code lines | pinned`), longest functions (`rank | path | function | lines | code lines |
  pinned`), excluded paths (`path | rule`), skipped files (`path | reason`), scanner limits, change section.
- Ordering: by lines descending, then path, then name.
- **ChangeEntry**: area total delta; item delta (`+n`/`-n`); `entered`/`left`; `first report` when no copy exists.
