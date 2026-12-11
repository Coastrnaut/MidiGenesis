# Status: RP-233 rounds inventory and allow-list

2026-12-10 (EST), research agent. Walk commit `23c675bff2ca2ea24a11fde3973211ce7db58757` (same as RP-189). Nothing
renamed, reworded, moved or deleted; not committed.

Outputs: `docs/lab/research-review-audit/rp-233/terms.txt` (27 words), `inventory.tsv` (36,975 rows, about 2.7 MB),
`allow-list.tsv` (8 folder, 21 file, 18 name entries), `README.md`.

Quickstart results:
1. Text recount on the walk commit: 31,387 lines = the inventory's text lines (36,773 text rows, one per word per line).
2. Path recount: 201 paths = 202 path rows on 201 paths (one path carries two words). Today's tree also gives 201.
3. Live rows covered by a file or folder entry: 0.
4. Kept rows without an entry: 0 (gated-spec paths by full-path name entries; literature and frozen-name lines by name
   entries).
5. `git status --short`: only this feature's and RP-189's new folders.

Counts: live 17,205 rows (15,518 lines in 213 files; 48 live paths), kept 19,604, other-meaning 166. Baseline
difference (285 / 925 / 32,822 / 129 / 2,915 vs 201 / 878 / 31,387 / 64 / 2,191) explained in the README.
Literature review-round files: 261 (116 by path) vs the brief's 194, reported not forced.

`rulings-2026-12-10.md` was not read: its matches were taken with `git grep -o` (line number and word only).

Blocked: T012 (engineering confirms B25/B27 reads `allow-list.tsv`).
