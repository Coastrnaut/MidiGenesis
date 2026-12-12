# Research: MG-3445

Read on 2026-12-12 on `research/paper`.

- **R1 Files.** Nine: RP-239, 240, 241, 242, 245, 251, 388, 485, 723. Seven have `From:` lines, 101 in total; RP-388 and
  RP-723 have none. All research ids in those lines exist in the ledger, so all nine files pass the rules of the spec.
- **R2 `source: RP-NNN`.** It occurs only as a placeholder in backquotes in RP-723, next to the bad example
  `source RP-12`; hence FR-006.
- **R3 Main.** `docs/lab/paper/rules` does not exist on main at db4cb7b6b; hence the `0 rules files` line.
- **R4 Alternative.** Adding the lint to `doc-links` or `markdown-counts`: rejected, they have no list of research ids.
