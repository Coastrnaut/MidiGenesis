# Contract: move and reader rules

1. A file stays only for `registration` or `hash-pinned`; all others move to `docs/lab/engineering/history/`, path
   below `rounds/` kept.
2. A move keeps the blob hash and is appended to the path map.
3. Every live reader is repointed in the same change; frozen citations are never edited.
4. The dangling-reader check resolves frozen citations through the path maps and fails on a planted live dangling
   reader.
5. Research-path readers change only with the matching research rename.
6. Registration list, `validate`, `evidence` and `owner-review` outputs are unchanged.

Research ruling §165 (amends rules 1, 2 and 4):

7. The stay set is broad: registration, `frozen.json`, hash-pinned (manifest, frozen, preregistration, ledger
   evidence), run-of-record, paper pin, gate-pinned shell, `specs/`; undecided files stay.
8. The map `engineering-history-map.tsv` holds `old_path new_path sha256_before sha256_after feature`; before equals
   after.
9. `governance.history_path_map` fails on any unresolved or hash-mismatched citation in a frozen or gated record.
10. Path-resolving readers read the map in a commit before the move commit, in the same gated change.
11. No holdout walk, no research/paper move by engineering, gate-pinned shells stay until filled.
