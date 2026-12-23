# Contract: MG-4161

## studio branch diff --from A --to B --json
- `counts.notes_renumbered` (new, integer): notes of equal content with a new number; they are not in added/removed.
- `summary` adds "Renumbered: N." when N > 0. Other fields unchanged.

## studio branch merge --from B --branch A --dry-run --json
- `left_out` may name `chord:<tick>` / `section:<bar>` (`outside_scope`) and `setting:<name>`.
- `taken` may name `setting:<name>`.
- Agreement on a branch merged into an unchanged target, whole song: note items taken = added + removed + modified +
  moved + 2 x renumbered of the diff from the target to the branch; each counted chord, section and setting is in
  `taken` or `left_out`.
