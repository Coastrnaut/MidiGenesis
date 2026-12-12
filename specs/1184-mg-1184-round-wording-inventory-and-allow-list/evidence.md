# Evidence: MG-1184 round wording inventory

Run on slot-8, branch feat/mg-1184-1192-r1 (base origin/round8/specs c034e1d7c merged with origin/fix/g-r8-1-gate2,
HEAD 2a82d5148 plus this feature's working tree), Release Ninja build, Git Bash.

## Planted tree (SC-002, SC-004)

`ctest -R "^governance\.round_wording_inventory$"`: Passed (2.2 s). The inventory of
tests/governance/r8/round_wording/tree equals expected.tsv byte for byte: live (notes/live.md line 3 "Round 6",
notes/two.md two words on one line, src/stats.cpp joined `r6_`), kept (folder row, file row, name row
`kept-r5.md`, registration path docs/lab/paper/deviations.md), other-meaning (`round-trip`), path rows
(`tests/r6_x.txt` file-name, `tests/r7/` folder), kinds test-name, label, doc, data, identifier; the binary
data/blob.bin is skipped. The planted bad lists (empty reason, unknown reason, unknown kind, duplicate row, orphan
`name` row, missing file) and a bad option each exit 2 with their message. The planted path uses `r6_x.txt` rather
than `r6_x.cmake` so no other CMake check reads a planted file.

## Real tree (SC-001, FR-009, FR-012)

- `--inventory`: 184,891 rows, 9.2 s (under 30 s); a second run is byte-identical.
- `--summary` totals: live_lines=62211 live_files=3635 live_paths=4211 distinct_lines=145797 distinct_paths=5466.
- Path recount (quickstart step 3): 5,466 = distinct_paths. Difference 0.
- Line recount (quickstart step 2): 145,871. The inventory has 145,797. All 74 extra lines are lines where a joined
  prefix only occurs right after a letter or digit, which FR-002 (b) excludes: `ground_` (49 lines, e.g.
  af_ground_bass), `char8_` (7), `dround_` (5, -DROUND_TRIP), `nr8f` (4), `nr6_` (4), `governancexr6_` (3, a planted
  name) and three hex strings ending in `r8f`. The plain `-F` recount cannot see the character before a match, so it
  is an upper bound for the joined list; the whole-word list matches exactly. Lead decision (reversible): keep
  FR-002's boundary rule (no false matches on `ground_bass`), record the 74 here, and state it in quickstart.md.

## Registration paths (SC-003)

- `mg_ledger registration-paths`: 25 paths (the fixed list plus tracked `*frozen.json` and the files they name).
- `mg_ledger registration-unchanged --base origin/round8/specs`: OK, 25 files byte-identical. Against origin/main
  the two deviation logs differ only because main has appended items 60-62 since round8/specs forked; this branch
  does not touch them (checked again after the final `git merge origin/main`).

## Decisions

- Areas: `docs` splits like `tests` (`docs/lab`, `docs/cli`, ...), and `docs/lab/engineering` is its own area, so
  research's docs/lab and engineering's records count apart (MG-1185 US3).
- The `name` row pairing rule (FR-005) applies to engineering-owned lists. research-allow-list.tsv follows its RP-233
  contract, where a name row is a bare kept string (for example `review round`), and `check-name` rows name a check,
  not a file. The planted orphan-name case is refused.
- The summary adds `distinct_paths=` to each line so the path recount can be compared directly.
- Without `--ledger-tool` the command calls the same ledger function in process (registrationPaths at HEAD).
