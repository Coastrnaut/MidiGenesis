# Contract: fixture moves

1. Every `move` row of research.md R1 is moved with `git mv` in a move-only commit; nothing else changes in that commit.
2. After the change, each old `move` path is absent and its new path holds the same files with the same blob hashes.
3. `tests/fixtures/r6/` has the same file list and blob hashes as before.
4. `tests/fixtures/README.md` has one line per pinned folder: folder, reason, where the plain-named fixtures are.
5. The path map gains exactly one row per moved entry and per moved file, feature `MG-1187`.
6. `ctest -N` sorted names before = after; `mg_ledger registration-unchanged --base <before>` passes;
   `mg_ledger validate` result unchanged.
7. The inventory reports 0 live path rows under `tests/fixtures/` outside allow-listed rows and 0 live reader lines
   naming an old moved path; content matches are listed in `evidence/content-matches.txt`; the `tests` ratchet row
   equals the after counts.
