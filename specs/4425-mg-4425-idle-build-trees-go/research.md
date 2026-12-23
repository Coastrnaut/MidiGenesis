# Research: MG-4425

All tries were made on 2026-12-23 on small planted folders with CMake 4.4.0 on Windows 11, never on real build trees.

## R1 What exists

- `cmake/agent_slot.cmake`: `list` shows slots 1 to 8 only and says "built" or "cold"; `release` keeps the build tree on
  purpose. No action removes anything.
- `cmake/gate.cmake`, `_gate_prune_temp`: removes `mg*` entries older than 24 h from the temporary folder. Build trees are
  not its subject.
- `cmake/build_token.cmake` starts `mg_job_run.exe` from this checkout's build tree or else from the main checkout's, and
  `agent_slot.cmake` takes `mg_ledger.exe` from the main checkout's. So every program that a script names by path is in
  the main checkout: keeping the main checkout covers them (FR-009).

**Decision**: a new action of agent_slot.cmake. **Alternative**: a separate script; rejected, two places would then
know what a work folder is.

## R2 Is a program from the tree running?

- Renaming the tree as a test: **does not work**. On this Windows a folder can be renamed while a program from it runs
  and while another process stands in it (tried both).
- Opening a program file for writing: works. `file(LOCK)` on a running `.exe` fails, on one that isn't running it
  succeeds and leaves content and time unchanged (tried). The failure is a fatal error in CMake, so the probe
  runs in a child process.
- Asking the system for a process list needs PowerShell or a system call: against the rule of these scripts.
- Linux: `/proc/<n>/exe` and `/proc/<n>/cwd` are links that a CMake script can read.

**Decision**: write probe of `*.exe` and `*.dll` on Windows, `/proc` on Linux, deletion refused elsewhere. A shell that only
stands in the tree is not seen; that costs nothing, since everything in a tree can be built again. Tools that work on
the tree without being in it (compiler, ninja, ctest) are covered by the token record, the 2 hours and the gate check.

## R3 Is a branch merged?

`git merge-base --is-ancestor <tip> <base>` also says yes for a branch made a moment ago. The branch's own log
(`git reflog show`) tells: when its oldest entry is the present tip, it never moved. Without a log it counts as not
merged. **Decision**: ancestor and moved.

## R4 When was a tree last used?

Newest time of: `CMakeCache.txt`, `build.ninja`, `.ninja_log`, `.ninja_deps`, `Testing/TAG`,
`Testing/Temporary/LastTest.log`, `CMakeFiles/generate.stamp`, the folders directly in the tree, and the work folder's
`logs/HEAD` in Git (commit, checkout, merge). The Git index is left out: every `git status` of a heartbeat can write
it, and the folder would never look idle.

## R5 Walking a tree in CMake

- `file(GLOB)` finds names with a leading dot. A name with `;` breaks the list, one with `[` joins list entries, and a
  folder name with `[` is read as a pattern. Brackets are masked while the list is split and escaped in the pattern
  (tried); a name with `;` can't be told apart safely, so the tree is kept.
- `GLOB_RECURSE` would list below protected names; the walk goes folder by folder and matches the name first.
- `file(REMOVE_RECURSE)` removes read-only files and removes a junction without touching its target (tried).
- `IS_SYMLINK` is true for a junction (tried).

## R6 Which trees hold protected names?

Two test programs of mg_core_tests carry the word in their name, so their object folders do too. The lead decided on
2026-12-23 that such entries stay and the rest goes. The ancestors of a protected entry are the only folders that are
emptied entry by entry; every other child goes as a whole.

## R7 A removal that was broken off

Removing changes the times of folders, so the rest would look freshly used. **Decision**: a marker file
`mg-removal-started` is written into the tree first; `CMakeCache.txt` and the marker go last. A tree with a marker that
is newer than its build files skips the time rule, all other rules hold.
