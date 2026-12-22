# Loop x: engineering tooling, gates, measurements and record keeping

17 items, one row each in `rp-loop-x.tsv`: met 9, covered 5, not-worth-it 2, needs-engineering 1. Code and the
engineering ledger were read on origin/main 4ed0625108, research records on research/paper cebf57e1d4. No build, test or
product program was run. "Met" means that the code, test or document was found by reading, not that it was run.

## 1. Real gaps

1. **Removing a worktree can delete songs without a warning** (RP-422, task E1). No id found.
2. **An evidence bundle that would pass 2 GiB cannot be written, and none is split** (RP-422, RP-718).
   `tools/evidence/bundle.cpp:587` stops with `evidence.io.zip64`; the limit is at `tools/evidence/zipstore.cpp:49`.
   Covered by MG-2101 (pending: parts with hashes, large archives) and MG-1506 (pending: checking the parts). Two notes for
   MG-2101: the comment in `tools/evidence/zipstore.h` says 4 GiB, but the code stops at 2 GiB; and no criterion asks for
   the secret check to read the rejoined archive, so a secret cut in two by a part boundary could be missed.
3. **MG-2141 is still pending, but its fix and test are on main** (RP-661, RP-718): the depth limit at
   `src/mcp/studio/studio_toolsafety_oracle.cpp:289` and the test in `tests/r6/toolsafety/fuzz/fuzz_check.cpp:130-175`.
   The commit is part of c80b3955bc, the commit named by the batch N gate. Engineering should confirm the test's result in
   that gate log and then record it. The unclear "Fuzz recheck" row at `docs/lab/engineering/backlog.md:120` most likely
   means this crash (RP-773), so it can be closed at the same time.
4. **The command-line runbook is out of date** (RP-694), and one line of a research report is wrong (RP-695): section 3.

## 2. Engineering task

**E1 (RP-422): list ignored songs before a worktree is removed.** The slot release check at `cmake/agent_slot.cmake:89` uses
`git status --porcelain --untracked-files=normal`, which does not show ignored files, and `out/` is ignored
(`.gitignore:73`). Slots stay in place, but other worktrees are removed with `git worktree remove`. In a scratch
repository that command deleted a worktree holding an ignored `out/songs/a.mid`, with exit code 0 and no message.

Change: add a read-only check to `cmake/agent_slot.cmake` (for example `-DACTION=check-remove -DWORKTREE=<path>`) that
lists `.mid` files and `songs/index.csv` files under the worktree's `out/`, and use it before each removal. It skips
sealed folders by name and never opens a file. It exits with an error and the list when it finds any.

*Acceptance test (scratch repository, no build):*
- Planted failure: a clean, merged worktree with one ignored `out/run1/songs/a.mid` is refused and the file is named.
  With the check taken out, the removal succeeds and the song is gone, so the test fails.
- The same worktree without the song is accepted.
- A song that is present with the same hash in a named backup folder is accepted.

This is small. It matters only while songs are still made inside worktrees; if they are not, close it.

## 3. Wrong or stale sentences (nothing edited)

| Where | Old text | New text |
|---|---|---|
| `docs/lab/engineering/runs/cli-backend-runbook.md:14` | "The studio's in-app path never uses the CLI." | "Since the owner's change of 2026-12-13 the studio may also use the CLI, only when the person chooses it and gives consent; it is always announced." |
| same file, line 31 | "3. Pending (MG-1209): the auth preflight refuses to start when an API-key variable is set and logs the auth mode." | "3. The auth preflight (MG-1209) refuses to start when an API-key variable is set and logs the auth mode." |
| same file, line 32 | "4. Pending (MG-1215): `mg_real_run` gains `--backend cli`. Until it lands there is no CLI run command to type." | "4. `mg_real_run` has `--backend cli` (MG-1215) for `fullsong` and `aisong` only. A real run needs `--provider claude`, `--cli-program`, `--cli-version`, `--usage-file`, `--usage-start` and an authorization record of mode subscription." |
| `docs/lab/eng-support/process-friction.md:59` | "- MG-203, MG-222, MG-241..MG-245 (7): set back to pending" | "- MG-203, MG-241..MG-245 (6): set back to pending" |

The runbook belongs to engineering. The options were read in `tests/tools/real_validation.cpp:1-12, 2492-2614`. In the last
row the total of 11 stays right (6+2+1+1+1). MG-222 was blocked, not passed, before commit 1a97e3f6e0.

Optional and small: `docs/lab/paper/tools/integrate.py:522` prints a fixed 0 for "Duplicate study within a reason". The
value is right, because line 396 refuses to count a work twice (392 counted links, none repeated). Computing it from the
links would make the line a real check; the planted case is a register with one work counted twice, which must give 1.

## 4. Search words used in the engineering ledger

- Songs lost with a worktree: "worktree removal", "worktree", "custody", "backup of run", "before cleanup", "songs ...
  worktree / lost / copied", "ignored files", "gitignored". Nothing covers it.
- Secret check of a rejoined archive: "bundle split", "parts", "100 MB" in the ledger; "secret" with "archive", "zip",
  "bundle" or "part" in the tools. Nothing found.
- Leading silence in an imported hook (RP-694): "leading silence", "leading rest", "pickup", "imported motif", "motif
  import". MG-1071 (pass) covers the import but does not mention silence. No defect was shown, so no task is proposed.

## 5. Not checked

- No gate log was opened for the depth test, and no test was run for any item.
- The long-path tests of MG-1139 and MG-1282 were not opened; only their ledger state was read.
- For RP-694 most matches rest on the ledger's text and state, not on reading each test.
- "70 of 73" was found in a second record, not recounted from the raw runs.
- For RP-705, the DPI count (0 of 407), the layout figure and the export-dialog count were not located in the tracked
  documents searched. The old branches were not searched.
