# Research: MG-4730

Sources: the code at 59a1d5d98b, the documented behaviour of git (`git help worktree`, `git help ls-files`), and measurements of 2026-12-25 (scripts in C:/GIT/MidiGenesis-tmp/w-4730/).

## R1. Does git protect the songs by itself?

- Decision: no. Without force it refuses only for changed tracked and for untracked files. Ignored files don't count as untracked there, and are deleted. Files marked
  `assume-unchanged` aren't noticed, and force skips the check.
- To be shown by the first test, which is red before the change.

## R2. Walk the folders or ask git for ignored files?

- Decision: walk, with the check of each name before entry.
- Alternative: `git ls-files --others --ignored`. Refused: git would enter closed folders to list them.

## R3. Closed folder: go on or refuse?

- Decision: refuse, unless git tracks the folder and has all of it. A silent deletion of something that nobody may look at is the worst case.
- Git tracks 5 closed folders in every worktree (counted, not listed), so "refuse for each" would stop every removal. The question "all of it?" is asked of Git, whose own removal compares the
  same folders; the answer is used only as yes or no.
- Alternatives: name it and go on (refused for the same reason); refuse for each (stops everything).

## R4. Test songs in build folders

- Decision: exempt a short list of test output folders, only directly in a proven build tree. Reason: 161,093 test songs lie there, so without the list no worktree in which the tests ran could
  be removed, and people would look for a way around the check.
- What the list leaves out is what people made: about 380 songs in folders such as `ctl-dev`, or directly in the build tree.
- Alternatives: no exemption (the earlier decision; stops nearly every removal); the whole build folder (loses the 380).

## R5. How to tell that a song is in Git

- Decision: the guard computes Git's object id (SHA-1 of the header and the bytes) and compares it with the id in the commit. This doesn't depend on Git's index, its time stamps or its marks.
- `core.autocrlf` is on here, so `.mgl` files have CR LF on disk and LF in Git. The guard accepts that only when every line ends with CR LF: then Git writes the same bytes again.
- Alternative: `git diff --name-only HEAD`. Refused: it doesn't see files marked `assume-unchanged`.

## R6. Junctions

- Measured with git 2.55.0.windows.3 in a made-up repository (`junction-git.cmake`): with and without force the files behind the junction stay, the exit code is 0, and the junction stays on
  disk with the folders above it.
- Microsoft's `is_symlink` is false for a junction; `symlink_status().type()` tells it apart. The guard goes by the type and refuses everything it doesn't know.
- CMake's `file(REMOVE_RECURSE)` removes a junction as a link (test `governance.r6_agent_slot_builds`, case "linked"). `std::filesystem::remove_all` runs only after the check said "safe".

## R7. Text search for new removals

- Decision: a reviewed list with a count for each file (FR-011). `remove_all` on a worktree path can't be told from others by its text, so the count is taken in every file that speaks of worktrees.
