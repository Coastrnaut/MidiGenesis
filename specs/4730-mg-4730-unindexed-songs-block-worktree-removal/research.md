# Research: MG-4730

Sources: the code at 59a1d5d98b and the documented behaviour of git (`git help worktree`, `git help ls-files`). Nothing was run.

## R1. Does git protect the songs by itself?

- Decision: no. Without force it refuses only for changed tracked and for untracked files. Ignored files don't count as untracked there, and are deleted.
- To be shown by the first test, which is red before the change.

## R2. Walk the folders or ask git for ignored files?

- Decision: walk, with the check of each name before entry.
- Alternative: `git ls-files --others --ignored`. Refused: git would enter closed folders to list them.

## R3. Closed folder: go on or refuse?

- Decision: refuse, unless git tracks the folder. A silent deletion of something that nobody may look at is the worst case.
- Alternative: name it and go on. Refused for the same reason.

## R4. Test songs in build folders

- Decision: treat them as songs. A rule "build folders don't count" would also hide real songs from a session that ran there.
