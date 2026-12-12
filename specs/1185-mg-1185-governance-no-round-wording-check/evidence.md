# Evidence: MG-1185 governance.no_round_wording

Slot-8, branch feat/mg-1184-1192-r1, Release Ninja build.

- `ctest -R round_wording` (test pool): governance.round_wording_inventory, governance.no_round_wording_planted and
  governance.no_round_wording all pass after the ratchet was written from the tree (planted run 5.6 s).
- Planted cases (tests/governance/r8/round_wording_check): live `round9` on live/notes.md line 2 fails with
  `live lines=1 allowed=0` and `live/notes.md:2: round9`; the allow-listed copy kept/notes.md and the round-trip line
  are not counted; tests area 5 live lines: allowed 4 fails, 5 passes, 6 passes with `ratchet can be lowered: tests
  6 -> 5`; docs/lab is its own area (`docs/lab lines=1 allowed=0`; docs/lab/kept/ kept by a research-style folder
  row); duplicate area, negative and non-integer values exit 2. On a committed git copy: a raised value fails with
  `ratchet values only go down: tests 5 -> 6`, an added non-zero row fails (`new-area 0 -> 2`), `--lower-ratchet`
  lowers only and a second check prints no hint (SC-001, SC-005).
- Real tree: `--check` passes in 7.5 s (FR-012) with docs/lab/history-words/engineering-ratchet.tsv written from
  `--write-baseline` of the same tree (SC-002). The ratchet is re-measured at the group's final merge with main.
  Stale allow-list rows print as warnings (research rows whose files are not on this branch yet, and `rereview`,
  which covers no round match).
- SC-003: a fixed-string search for `*`, `?`, `[`, `^`, `$` in the rules files finds only the literal phrase
  `[math]::round(` (a PowerShell call) in engineering-other-meanings.txt; every rules file is read as plain strings,
  none is used as a pattern.
- Decisions: the ratchet reader also accepts the four-column `--write-baseline` form (area, lines, files, paths); the
  path hint reads `ratchet can be lowered: <area> paths <old> -> <new>`; an over-area listing prints every live line
  of that area, changed files first.
