# Kept branches audit (Round 8 planning, 2026-12-09)

Read-only audit of every branch that is not merged into main, plus `run/paid-build`. Main at audit time:
`07a97733e`. Branches were read only through git objects (`git log`, `git cherry`, `git diff`, `git show`,
`git rev-parse <rev>:<path>`). Nothing was checked out, deleted, pushed or merged. `round8/*` branches are excluded.

## Method

For each branch:

- merge-base with main, commits behind/ahead (`git rev-list --left-right --count main...<branch>`);
- `git cherry main <branch>`: `+` = no patch-equivalent commit on main, `-` = patch-equivalent commit on main;
- content check of every file the branch changed since its merge-base: the branch blob equals main's current blob
  ("same"), the branch blob appears in some earlier main revision of that path ("seen on main": main has since moved
  on), or the branch blob never appeared on main ("never on main");
- for `+` commits whose files are "never on main", the fix itself was searched on main by subject and by code
  (`git grep`, `git log --grep`) to find a different commit doing the same change;
- ledger state of the MG ids on main's `.autonomy/ledger.json`.

Classes: **in main** (patch-equivalent or same content), **superseded** (main has a different or later version of the
same change), **unique** (work not on main), **in use** (checked out by a slot or tied to a paid run or an active
session).

## Table

| Branch | Head | Behind / ahead | Cherry + / - | Class | Evidence | Recommendation |
|---|---|---|---|---|---|---|
| chore/c55-linux-package (also origin) | 6b25a5a15 | 315 / 7 | 3 / 0 | superseded; in use (slot-1) | 3351956f2, 2f771a868, ac7149dca: C55 TGZ package, licence texts committed under docs/licenses/texts, linux-ci package smoke. Main landed C55 as a clean redo: ba41865ba (merge claude/linux-ci-c55-clean 6064f35c4) and a1a502388 "C55 ... without repository licence texts"; main's MidiGenesisInstall.cmake:64-67 says GPL-3 and LGPL-2.1 "are never committed". The branch's GPL-3.0.txt and LGPL-2.1.txt were deliberately not taken. | delete after slot-1 is released: rejected variant of C55, main has the clean version |
| claude/linux-ci-speed-a6a471 (also origin) | 0c8a22d27 | 302 / 12 | 5 / 0 | superseded | Contains all of chore/c55-linux-package (ancestor) plus 0e51f4b02 (pinned sccache, 8 shards) and 42c8fdea6 (apt timeouts/retries). Main's linux-ci.yml has the pinned sccache in the Actions cache (lines 10-14, 82-109), 8 duration-balanced shards and the short apt timeouts (59-60), landed through ba41865ba. | delete: everything landed on main in the clean C55 merge |
| feat/amend1207-a-f | 42785c7f4 | 2887 / 29 | 21 / 5 | unique (duplicate of MG-896) | feat/mg-896-consent-store is its ancestor. Its 21 `+` commits are exactly the MG-896 commits; its 5 other commits (6356c3c03, ae52529c8, 641c1c642, 5ae976cb6, 42785c7f4: amendment-queue and readiness docs) are `-` (in main). | delete once MG-896 is kept on its own branch (redundant copy); owner judgment, see below |
| feat/mg-896-consent-store | fe3154863 | 2969 / 25 | 21 / 2 | **unique** | MG-896 "One consent store for the studio CLI and the studio window" is `pending` on main's ledger. Full Spec Kit run (specify..converge, checklist 28/28, T001-T018 done, slot full Release 1684/1688). Adds Qt-free src/workspace/consent_store.cpp + include/midigenesis/workspace/consent_store.h (not on main), test cli.r6_consent_single_store, parity scripts, docs/cli/provider-state.md. 30 of its 31 changed files were never on main. Main has not touched src/qt/consent.cpp, consent.h, src/cli/studio_provider.cpp, tests/qt/test_consent.cpp or parity_check.cpp since the merge-base; only scripts/experiments/studio.py moved (41 main commits; the branch only regenerated its wrappers). | **keep; merge later** (post paid-window sweep): finished work, needs main merged in, studio.py wrappers regenerated, specs re-checked and a gate |
| feat/mg-960-965-equivalence-removal | 0fe13cf72 | 1877 / 42 | 41 / 0 | superseded | 60 files changed: 33 same as main, the other 27 (specs/960..965) appear in main's history and were later edited on main. MG-960..965 are `pass` on main (source revisions 7e989294a, 8c7c48f00, d477a5040). | delete: early group branch, features passed on main through later branches |
| feat/mg-970-973-evidence-harnesses | ee4d23451 | 1917 / 32 | 31 / 0 | superseded | Spec Kit planning commits only (bind a4f151dc2 .. analyze e5d948eac), files are specs/970..973. 21 same as main, 10 seen on main, 10 never on main (all specs/972 planning drafts). MG-970..973 are `pass` on main (8c7c48f00 / 7e989294a) with main's own later spec versions. | delete: planning drafts replaced by the gated specs on main |
| feat/mg-974-975-corpus-harnesses | 86994c1a4 | 1912 / 17 | 16 / 0 | superseded | Spec Kit planning commits only (a83373bc5 .. 157b12429). 14 specs/975 files never on main (early drafts, e.g. contracts/kit.md, no-peek.md). MG-974 and MG-975 are `pass` on main (7e989294a). | delete: planning drafts replaced by the gated specs on main |
| feat/mg-976-979-entry-tests-1 | 19c029555 | 1765 / 30 | 29 / 0 | superseded | 44 files: 30 same as main, 14 seen on main (later edited). MG-976..979 are `pass` on main (d477a5040), closed through feat/mg-976-978-close (7f7f389af) and feat/mg-979-980-close (df0676926). | delete |
| feat/mg-980-982-entry-tests-2 | dae8609ff | 1817 / 22 | 21 / 0 | superseded | 36 files: 30 same as main, 6 seen on main. MG-980..982 are `pass` on main (d477a5040), closed through df0676926 and 9b0009a25. | delete |
| integ/f7-linux (also origin) | 8e9612e19 | 753 / 13 | 8 / 2 | superseded | F7-1 and F7-10 are `-`. The `+` fixes landed on main as the macOS fixes: F7-2 = MAC-BUILD-012 b034613a2 (loadFreezeEntries); F7-5 = MAC-TEST-031 (program suffix); F7-6 = MAC-TEST-033 38a454552 / 832f33902 (copy2); F7-7 and F7-9 = MAC-TEST-036 fc631e947 (no absolute local paths); F7-8 = MAC-RUN-015 (python3 off Windows, main tools/evidence/release.cpp:189, op_session.cpp:138, equiv_run.cpp:156); F7-4 = MAC-TEST-034 (poller listed once). Its op_check.py and run_state.cpp are older than main's (main added MG-963/MG-959b content since). | delete |
| integ/f8-linux (also origin) | a20120f71 | 620 / 3 | 2 / 0 | superseded | F8-1 f2a8dda88 = main 93595050c MAC-TEST-039 (absolute planted path for research.r7_equiv_e41). F8-2 a20120f71 (test waits for a fresh second) is replaced by a product fix on main: 26c343b1d MAC-TEST-037b (release assemble reserves <stamp>-<n>, tools/evidence/release.cpp:467-490) plus ddee2c681 MAC-TEST-037c. | delete |
| integ/f9-main-precheck (also origin) | 26f6f1d37 | 560 / 2 | 1 / 0 | superseded; checked out in worktree integ-f6-linux | One `+` commit, F9-1 (windows_only rows with present 0 are not lost names in governance.r6_test_lists_per_area). Main has the same rule from ffe0baf77 MAC-TEST-041 (tests/r6/process/test_lists_per_area.cmake:145-148). The other 32 differing files are older copies from its 560-commit-old base. | delete after the integ-f6-linux worktree is removed |
| run/x38-regen | 95e791ade | 1412 / 11 | 11 / 0 | **unique**; in use (slot-7) | 11 docs commits (6e40bc99f .. 95e791ade): X38 run plan for the MG-286/MG-375/MG-642 corpus regeneration and its bash scripts, all under docs/lab/engineering/rounds/round6/x38/ (finalize.sh, run-plan.md, run_mg286_local.sh, run_mg375_local.sh, watch.sh); none on main (main has no x38/ folder). Main records the X38 results (ed0cc1594, ed57f6ae1, 628769c47) but not this plan. | keep while slot-7 / X38 work is open; then owner decides whether run-plan.md goes to main as the run record (the .sh files conflict with the C++/CMake tooling rule unless kept as a historical record) |
| run/paid-build | 17c4a82bd | 704 / 0 | 0 / 0 | in main; in use (slot-4) | Fully merged (head is main commit 17c4a82bd "key-ring hard stop back to 2026-12-12 23:59 EST"). Build for the paid runs. | keep until the paid window closes (2026-12-12 23:59 EST) and slot-4 is released; then delete (no unique content) |
| research/paper (also origin) | 44a8f02ea | 20 / 25 | 24 / 0 | **unique**; in use (research session, worktree research-paper) | Active research branch, last commit 2026-12-09 17:16. Unique docs: certificate-b-checklist-2026-12-09.md, baseline-readiness-note.md, paper/v2/rp031-stage1-commands.md, rev14/15/18 review-audit notes, run-readiness-matrix update, CLAUDE.md research section. | keep (owned by the research session; merged into main by its own process) |
| origin/platform/macos-arm64 (remote only) | fbbfb73fa | 127 / 339 | 270 / 1 | in main except the channel log; in use (Mac session) | Since its last merge of main (285dd7df1) the branch changed 2 files: cmake/MidiGenesisInstall.cmake, now identical to main (MAC-CI-007 cherry-picked as a8bd4a5f7 / 227f74615), and docs/lab/macos.md (+2263 lines of channel messages, not on main). The 270 `+` commits are MAC-* fixes picked onto main under new ids (for example MAC-BUILD-012, MAC-TEST-033, MAC-RUN-015). | keep: the Mac session pushes only there and macos.md is the live channel; owner decides later whether macos.md is merged as a record |

## Counts

- Audited: 16 (13 local unmerged non-round8 branches, run/paid-build, research/paper, origin/platform/macos-arm64).
- In main / patch-equivalent: 1 (run/paid-build, also in use).
- Superseded: 10 (chore/c55-linux-package, claude/linux-ci-speed-a6a471, feat/mg-960-965, feat/mg-970-973,
  feat/mg-974-975, feat/mg-976-979-1, feat/mg-980-982-2, integ/f7-linux, integ/f8-linux, integ/f9-main-precheck).
- Unique: 4 (feat/mg-896-consent-store, feat/amend1207-a-f as its redundant copy, run/x38-regen, research/paper).
- Remote only, in use: 1 (origin/platform/macos-arm64; code in main, channel log unique).
- In use by a slot, worktree or session: c55 (slot-1), run/paid-build (slot-4), run/x38-regen (slot-7),
  integ/f9-main-precheck (worktree integ-f6-linux), research/paper (research-paper worktree), macos-arm64 (Mac session).

## Recommendation list

Delete (local and origin where present), once nothing holds them:

1. claude/linux-ci-speed-a6a471 (local + origin)
2. feat/mg-960-965-equivalence-removal
3. feat/mg-970-973-evidence-harnesses
4. feat/mg-974-975-corpus-harnesses
5. feat/mg-976-979-entry-tests-1
6. feat/mg-980-982-entry-tests-2
7. integ/f7-linux (local + origin)
8. integ/f8-linux (local + origin)
9. integ/f9-main-precheck (local + origin), after the integ-f6-linux worktree is removed
10. chore/c55-linux-package (local + origin), after slot-1 is released
11. run/paid-build, after the paid window closes and slot-4 is released
12. feat/amend1207-a-f, once the owner confirms feat/mg-896-consent-store is the branch kept for MG-896

Keep:

- feat/mg-896-consent-store: unique, complete MG-896 work; merge it in the post-experiments sweep.
- run/x38-regen: X38 run plan and scripts; in use by slot-7.
- research/paper: active research branch.
- origin/platform/macos-arm64: active Mac channel.

## Needs the owner's judgment

1. **MG-896 (feat/mg-896-consent-store)**: finished but never merged; MG-896 is still `pending` on main. Recommended
   default: merge it after the paid window (2026-12-12 23:59 EST) in the post-experiments sweep: merge main into the
   branch, regenerate the studio.py client wrappers and the CLI evidence reference, re-check the checklists, gate.
   Its consent-store design (per-user store, fail closed on damage, legacy import) changes consent handling, so it
   is not a routine pick; the Round 8 plan may want it as a Round 8 feature instead. Keep only one of the two
   branches: feat/mg-896-consent-store is the canonical name; feat/amend1207-a-f adds only commits already on main
   (plus merge resolutions of an old main).
2. **run/x38-regen**: whether run-plan.md (and the bash run scripts, as a historical record) should go to main as
   the record of the X38 regeneration, or stay only on the branch and the results repo. Default: merge run-plan.md
   only, docs only, after slot-7 is released.
3. **docs/lab/macos.md on platform/macos-arm64**: whether the channel log is merged into main at the X06 closeout or
   left on the branch. Default: leave it on the branch until the Mac session ends.
4. **Deleting origin branches** (c55, linux-ci-speed, f7, f8, f9) changes the remote; this needs the owner's go,
   as does every deletion in this list.
