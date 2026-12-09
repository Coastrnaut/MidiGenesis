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

## Deep review (hunk level, 2026-12-09)

Scope: the 10 branches classed superseded above, plus feat/amend1207-a-f. feat/mg-896-consent-store, run/x38-regen
and platform/macos-arm64 are reviewed separately. Method: for every `+` commit of `git cherry main <branch>`, each
added line of each hunk was looked up in main's current file. Where lines were missing, main was searched for the
same behaviour under another commit (`git log --grep`, `git grep`). For specs-only branches, each changed file was
checked for being identical to main or for its blob appearing in main's history (main had that exact content, then
moved on). Branch-only files under specs/ and .autonomy/ were listed with `git ls-tree` against main. Read-only
through git objects only.

**Result: nothing LOST.** Every hunk is either present on main or deliberately superseded. The only branch-only files
are early Spec Kit drafts of MG-972 and MG-975 that main deliberately redid. They are listed below and nothing on main
references them.

### chore/c55-linux-package (3 `+`) and claude/linux-ci-speed-a6a471 (5 `+`, contains c55)

- 3351956f2 C55 CPack per platform, INSTALL_RPATH `$ORIGIN/../lib`: present. Main MidiGenesisInstall.cmake:87-90
  (INSTALL_RPATH) and :167 (TGZ linux-x64), merged as ba41865ba / a1a502388.
- 2f771a868 licence texts from docs/licenses/texts (adds GPL-3.0.txt, LGPL-2.1.txt): **deliberately superseded**.
  Main's C55 redo ("without repository licence texts", a1a502388) takes the texts from
  MIDIGENESIS_LICENSE_TEXTS_DIR (/usr/share/common-licenses). Only LGPL-3.0 and GFDL-1.3 are kept as a macOS
  fallback. MidiGenesisInstall.cmake:64-67 says GPL-3 and LGPL-2.1 "are never committed", because the
  forbidden-term scan covers the whole tree. The branch's simpler foreach is also older than main's.
- ac7149dca linux-ci TGZ build, Xvfb smoke, 14-day artifact: present. Main linux-ci.yml:143-173.
- 0e51f4b02 pinned sccache with the Actions cache, 8 balanced shards: present. linux-ci.yml:10-14, 48, 82-109.
- 42c8fdea6 short apt timeouts and retries: present. linux-ci.yml:59-60.
- The rest of the branch diff is main being newer, not branch content:
  - the cancel-safe `${{ !cancelled() && ... }}` conditions replace `always()`;
  - timeout-minutes is 150, not 120;
  - the macOS DragNDrop/.app/codesign block and MAC-CI-007 come from C56;
  - the old single-job c55 workflow is replaced by the shard layout, which keeps the note-identity step
    (linux-ci.yml:181) and the windows_only listing (:183).
- Branch-only specs/.autonomy files: none.

### integ/f7-linux (8 `+`, 2 `-`)

- F7-2 d819d0c0a loadFreezeEntries: present, all lines (main b034613a2 MAC-BUILD-012).
- F7-3 7be1d6589 Qt includes allowed in the support headers, mg_test_font.h: present, other wording. Main
  test_oracle_allowlist.cmake:18, :29-30 (SUPPORT_FREE includes mg_test_font.h), :408 (Qt(Core|Gui|Test)/ allowed).
- F7-4 648055b7a poller listed once, name.exe = name: present. Main honesty-reasons.json (MAC-TEST-034 e9906e474),
  test_honesty.cpp:54-57 (.exe-insensitive key). Only one comment line differs.
- F7-5 2c43c82ba platform program suffix in 17 entry/equivalence tests: present, other form. Main writes it inline as
  `"mg_evidence.exe" if os.name == "nt" else "mg_evidence"`, for example test_e02_entry.py:44,50 and
  equiv_m4.py:225,585,794 (MAC-TEST-031 196b73977, carried by the 1a7b401e3 merge).
- F7-6 e9575b226 copy2 for the stand-in: present. Main run_entry_check.py:290, :318 (MAC-TEST-033/042).
- F7-7 07c14b7cc home folder written as `~` (relOf in run_state.cpp): present, other place. Main tools/evidence/run.cpp:122-139
  replaces the home folder with `~` in every run output (MAC-TEST-036 fc631e947); run_state.cpp:146 resolves USERPROFILE.
- F7-8 d27b77f04 python3 off Windows via kDefaultPython: present, other form. Main ternaries in equiv_run.cpp:156,
  op_session.cpp:138, release.cpp:189 (MAC-RUN-015). There is no shared constant, so a later tidy-up could add one.
  That is cosmetic only and not lost behaviour.
- F7-9 a3129b889 session.json checked for credential text only: present. Main op_check.py:285-302 (session.json named
  as the declared exception).
- Branch-only files: none. Its op_check.py and run_state.cpp are older than main's (main added the MG-963 oracle
  runner and MG-959b lint drafts).

### integ/f8-linux (2 `+`)

- F8-1 f2a8dda88 planted counterexample folder absolute on every platform: present. Main test_e41.py:24-25
  (MAC-TEST-039 93595050c).
- F8-2 a20120f71 test waits for a fresh second before each `assemble --dev-bin`: **deliberately superseded** by a
  product fix. Main 26c343b1d (MAC-TEST-037b): `mg_evidence release assemble` reserves `<stamp>-<n>` when the second
  is taken (release.cpp:467-490). ddee2c681 (MAC-TEST-037c) plants a taken stamp in release_check.py:142-160. The
  race is removed at the source instead of being timed around in the test.

### integ/f9-main-precheck (1 `+`)

- F9-1 26f6f1d37 off-Windows `present 0` registry rows are not lost names (TL-009): present. Main
  test_lists_per_area.cmake:145-158 (MAC-TEST-041 ffe0baf77).
- The branch also turned `;` into `,` before splitting rows. Main does not need that: MidiGenesisWindowsOnly.cmake:31
  refuses a REASON containing a semicolon at registration, and 0af51f67d fixed the one reason that had one.
- Its other 32 differing files are older copies from its base, 560 commits back.

### feat/mg-960-965, feat/mg-976-979-entry-tests-1, feat/mg-980-982-entry-tests-2 (specs only)

- Every changed file is under specs/. Each is identical to main (33, 30, 30 files) or its exact blob appears in
  main's history and was later edited on main (27, 14, 6 files). The branches hold nothing main never had.
- MG-960..965 and MG-976..982 are `pass` on main.
- Branch-only specs/.autonomy files: none.

### feat/mg-970-973-evidence-harnesses and feat/mg-974-975-corpus-harnesses (specs only)

- MG-970, 971 and 973 specs, and MG-974 specs: identical to main or seen in main's history.
- MG-972 and MG-975 specs (10 + 14 files, Dec 7 drafts): never on main. **Deliberately superseded**: main rebound
  both features on Dec 8 (8bec3e6f4 "bind(MG-972, MG-975)") and ran specify..checklist again (0dfda4a17..519af192e;
  62e86bafe..47598c20c). Both passed on that main version (source revision 7e989294a). The harness work merged through
  later branches (1b2de14e7, 95f1eabd2, 08f4eecdb).
- **Spec files that exist only on these branches** (drafts, not referenced by any main record, ledger or doc):
  - specs/972-mg-972-convert-runner-process/checklists/conversion.md, contracts/converted-tests.md;
  - specs/975-mg-975-runner-standins-recorded-input-checks/checklists/standins-nopeek.md and
    contracts/ctests.md, kit.md, no-peek.md, regeneration.md, standins.md.

  They are not evidence of record. Deleting the branches loses only these superseded drafts.

### feat/amend1207-a-f (21 `+`, 5 `-`)

- The 21 `+` commits are the MG-896 commits, identical to feat/mg-896-consent-store (its ancestor). The 5 `-` commits
  (amendment-queue, readiness and PM disposition docs) are on main.
- Its 3 merge commits bring in only older main content. In the MG-896 file set, it differs from
  feat/mg-896-consent-store in two ways:
  - The b5a299b12 merge took parity-report.md "from main". That **drops the MG-896 seam rows** (`consent record`,
    `consent show`; studio commands 9 seam / 79 cli_only on the 896 branch against 7 / 86 here).
  - It adds older main versions of studio.py, command-catalog.md, parity-map.json, cli.md and amendment-queue.md.
- So it is a worse copy of MG-896. Its specs/896 files are the same as the 896 branch's, and those are the only
  branch-only specs (covered by the separate MG-896 review).

### Final recommendations

| Branch | Final | Reason |
|---|---|---|
| chore/c55-linux-package | delete (after slot-1 is released; local + origin) | all hunks on main or deliberately dropped (GPL-3/LGPL-2.1 texts) |
| claude/linux-ci-speed-a6a471 | delete (local + origin) | all hunks on main |
| integ/f7-linux | delete (local + origin) | all 8 fixes on main as MAC-* commits |
| integ/f8-linux | delete (local + origin) | F8-1 on main; F8-2 replaced by the product fix MAC-TEST-037b |
| integ/f9-main-precheck | delete (after the integ-f6-linux worktree is removed; local + origin) | F9-1 on main as MAC-TEST-041 |
| feat/mg-960-965-equivalence-removal | delete | specs only, all content passed through main |
| feat/mg-970-973-evidence-harnesses | delete | specs only; MG-972 drafts superseded by main's Dec 8 rebind |
| feat/mg-974-975-corpus-harnesses | delete | specs only; MG-975 drafts superseded by main's Dec 8 rebind |
| feat/mg-976-979-entry-tests-1 | delete | specs only, all content passed through main |
| feat/mg-980-982-entry-tests-2 | delete | specs only, all content passed through main |
| feat/amend1207-a-f | delete | MG-896 copy with lost seam rows in parity-report.md; feat/mg-896-consent-store is the source to keep |

Every deletion still needs the owner's go. No cherry-pick and no new Round 8 item is needed for these 11 branches.
