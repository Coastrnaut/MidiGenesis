# Contract: move and reader rules

1. A file stays only for `registration` or `hash-pinned`; all others move to `docs/lab/engineering/history/`, path
   below `rounds/` kept.
2. A move keeps the blob hash and is appended to the path map.
3. Every live reader is repointed in the same change; frozen citations are never edited.
4. The dangling-reader check resolves frozen citations through the path maps and fails on a planted live dangling
   reader.
5. Research-path readers change only with the matching research rename.
6. Registration list, `validate`, `evidence` and `owner-review` outputs are unchanged.
