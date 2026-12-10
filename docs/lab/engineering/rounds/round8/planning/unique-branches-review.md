# Unique branches review (Round 8 planning, 2026-12-09)

Read-only review of the four branches the kept-branches audit (`round8/plan-branch-audit`,
`kept-branches-audit.md`) classed as unique. Main at review time: 07a97733e. Everything was read through git objects
(`log`, `diff`, `cherry`, `show`, `ls-tree`, `merge-tree --write-tree`). Nothing was checked out, merged, deleted or
pushed, and nothing was built. Slot-7 was not touched.

## 1. feat/mg-896-consent-store (fe3154863)

Merge base with main: aec49b619. 25 commits. 31 files changed (+2004/-82): a new Qt-free store
(`include/midigenesis/workspace/consent_store.h`, `src/workspace/consent_store.cpp`, 441 lines), the CLI routes in
`src/cli/studio_provider.cpp`, the Qt facade in `src/qt/consent.cpp`/`consent.h`, the test
`cli.r6_consent_single_store` (432 lines, six modes), a per-test store file in `tests/CMakeLists.txt`, parity scripts,
generated docs, and the spec folder. The branch also carries two amendment-queue docs commits (6356c3c03, ae52529c8)
that are already on main.

### 1.1 Code review

What is right:

- Qt-free core. The store is in mg_core (`src/workspace/`), includes only core and workspace headers, and needs no
  network. The Qt side is a thin facade.
- Fail closed. A damaged file (bad JSON, wrong schema, missing arrays) gives `ws.consent.store_damaged`, every read
  returns "no grant", and `update` refuses to overwrite the file. A grant with any invalid field is ignored. A dry run
  never imports and never grants. A busy lock (5 s bound) refuses the record and writes nothing.
- No silent grant on migration. Legacy song rows (`mg.studio.consent`, `--i-agree`) and window settings keys are
  imported once. An import marker (`song:<project>:<scope>:<16 hex>` or `settings:consent/<hash>`) keeps a revoked grant
  revoked, and revoke-all keeps the markers. A settings key whose hash does not match its value is skipped.
- Song binding. A song grant needs both the project id and a random 32-hex anchor stored in the song, so a pinned run
  that reuses a project id does not inherit an older song's grant. This is tested in the `narrow` mode.
- No credentials. Grants hold only provider, destination, model, scope, actor, time and source. The existing Qt test
  checks that the test key does not appear in the store file.
- Atomic write: write to a temporary file, then rename, with the rename retried within the lock wait for Windows
  readers.
- Offline default, the announced fallback, no silent switch and no resend are not touched. The store only answers
  "is there consent"; it sends nothing.

Findings (severity is my own call):

1. **Major (consent): a failed revoke is silent and the grant stays live.**
   - `ConsentStore::revoke` and `revokeAll` (`src/qt/consent.cpp`) clear the session grant, remove the legacy key and
     notify listeners even when `shared_->revokeProvider`/`revokeAll` fails. The failure is only stored in
     `lastError_`.
   - No caller reads `lastError()`: `provider_studio.cpp:501` and `claude_connect_service.cpp:204` call `revoke`, and
     the grant paths are `composer_session.cpp:267`, `mainwindow.cpp:1431` and `provider_studio.cpp:533`.
   - With the store busy (lock held for more than 5 s) or an I/O error, the window shows the grant as revoked, but the
     persistent grant is still in the file. The next `grantFor` returns Persistent.
   - Spec FR-005 says revoke MUST write the store; no FR covers a failed write. No test covers revoke on a busy store.
   - Fix: return a status from `revoke`/`revokeAll`, show the failure in the UI, and refuse sends for that
     destination until a revoke succeeds. Add a busy-store revoke test.
2. **Medium: race when breaking a stale lock.**
   - `StoreLock` removes a lock file older than 60 s and retries. Two waiters can both see the stale lock. A removes it
     and creates its own; then B removes A's new lock and creates its own. Both now hold the lock, and one update is
     lost.
   - The destructor also removes the path even if another process re-created it.
   - This needs a writer that died holding the lock, so it is rare. Fix: rename the stale lock to a unique name
     before deleting it, and store a token in the lock so the holder removes only its own.
3. **Medium (tests): some test processes may use the real per-user store.**
   - The per-test `MIDIGENESIS_CONSENT_STORE` loop in `tests/CMakeLists.txt` runs on the directory's test list
     before `oracles/CMakeLists.txt` is included. Oracle tests added after that point get no override and would fall
     back to `%APPDATA%/MidiGenesis/consent-store.json`.
   - Processes run outside CTest have no override either: evidence entry runs, `real_validation`, operator sessions.
     That includes E42, whose setup calls `studio consent record` (`tests/r6/e42/test_e42.cpp:89-109`;
     `tests/evidence/entries/m4/equiv_m4.py:589`). After the merge, such a run writes to and reads from the person's
     real consent store.
   - Fix: apply the override after every include, and give the evidence runner its own store path (a run-folder
     store).
4. **Medium (evidence compatibility): the merge changes recorded behaviour.**
   - `consent record` no longer writes a song row, and `consent show` gains `provider_grants`.
   - Fixtures that pin the old behaviour will need review: the m4 capture
     `tests/evidence/entries/m4/fixtures/captures/e42/consent-record.json` and the catalog/help captures
     (`tests/evidence/entries/*/help*.json`).
   - It is a change to a build input of the frozen RC1 binaries. It must not reach any run of the paid window.
5. **Low: the final path fallback is relative.** With no APPDATA, LOCALAPPDATA or HOME, the store goes to
   `MidiGenesis/consent-store.json` in the current directory, which could be a repository checkout. Refuse instead
   (`ws.consent.store_io`).
6. **Low: no fsync before the rename.** On a power loss the file can be empty. It then reads as damaged, which fails
   closed, but the store stays stuck until someone fixes the file by hand; there is no documented reset command.
7. **Low: the window rewrites the store every time it starts.** Every `ConsentStore` construction calls
   `recordProvider` once per legacy key. Each call takes the lock and rewrites the file, even when the marker already
   exists, because `update` always writes. Fix: skip the write when the change made no difference.
8. **Low (forward compatibility): unknown grants are dropped on write.** A grant of an unknown kind or with a bad
   field is dropped from the file on the next write, so an older build would erase a newer build's grants. Acceptable
   while the schema is `/1`. Record it as a rule for `/2`.
9. **Low (tests): the core store is only tested in Qt builds.**
   - `cli.r6_consent_single_store` is registered only when Qt is built, so the core-only preset never tests this
     mg_core code.
   - The `store` mode could be a core test.
   - No test injects a failure mid-replace (rename error, disk full).

Test strength otherwise is good: six modes cover damaged, busy, stale lock, two concurrent recorders on provider and
song grants, location order, CLI-to-window crossing, migration with a revoke and re-import attempt, and per-song
narrowing.

### 1.2 Trial merge with main

`git merge-tree --write-tree main feat/mg-896-consent-store` gives tree fc4dd4805 with 3 conflicts:

| File | Conflict | Resolution |
|---|---|---|
| `docs/lab/engineering/rounds/round6/amendment-queue.md` | add/add | take main's. The branch's version is an earlier copy of the same file; main has items (h) and the classification and disposition sections after it. |
| `docs/lab/reference/cli/parity-report.md` | content (counts table: main 138 studio commands, branch 96) | regenerate |
| `scripts/experiments/studio.py` | content (generated api block) | regenerate |

These merged cleanly but must still be regenerated, because they are generated files:

- `docs/lab/reference/cli/command-catalog.md`
- `docs/lab/reference/cli/parity-map.json`
- `docs/lab/engineering/rounds/round6/evidence-release/cli.md`
- the studio action audit (the consent dialogs gained `audit_reason`)

The branch's regeneration path no longer exists on main: `evidence.py cli-reference write` was replaced by MG-916
(`scripts/experiments/evidence.py:130-132` prints the replacement). On main, one step regenerates everything:
`cmake -P cmake/regen_generated.cmake` (or `cmake/goldens_update.cmake`). It covers the command catalog, the
evidence-release cli.md, the studio action audit and the studio.py api block (`cmake/regen_generated.cmake:8`,
`:116`).

The source files merge cleanly. Main has not changed `src/cli/studio_provider.cpp`, `src/qt/consent.cpp` or `consent.h`
since the merge base. The service API the store uses (`viewPreference`, `setViewPreference`, `readOnly`) is unchanged
(`include/midigenesis/workspace/service.h:223`, `:306-307`).

### 1.3 Ledger and spec state

- On main, MG-896 is `pending`: attempts 0, no source_revision, no started_utc, next action "bind feature and execute
  actual SpecKit workflow". All 5 predecessors (MG-893, 732, 694, 651, 652) are `pass`.
- The spec folder `specs/896-mg-896-one-consent-store-for-the-studio-cli-and` exists only on the branch (absent on
  main). It has all of the required files and `started.json` (2026-12-06T20:42:00Z).
- Checklists: requirements 16/16 and security 28/28, 0 open. tasks.md: 18/18 done.
- spec.md has no `[NEEDS CLARIFICATION` marker. The only match in the folder is the checklist line "No
  [NEEDS CLARIFICATION] markers remain".

Can it be recorded? The validator would accept it on a gate whose revision contains the spec. The ingredients are
there: the folder has the four required documents, 0 unticked items, no marker, and `started.json` satisfies NO-START.
But four things stand in the way:

- **Review fixes change the spec.** Fixing finding 1 needs a new FR (revoke failure). That has to happen before the
  gate, because editing spec or plan after the gate makes the evidence stale.
- **The recording window is closed.** Main's ledger takes no change until X06. Round 8 records live only on
  `round8/integ`, but MG-896 is a Round 6 id on main's ledger.
- **The run would be stale.** The branch's full run (1684/1688) is on an old main.
- **The test inputs it touches are frozen.** Main's E42/m4 captures must be checked against the new behaviour.

### 1.4 Recommendation

Keep. Do not merge before X06: it changes a build input of the frozen binaries, and E42 calls `consent record`. Merge
path after X06:

1. On a fresh branch from the post-X06 main, merge `feat/mg-896-consent-store`. Resolve: amendment-queue taken from
   main; parity report and studio.py regenerated with `cmake/regen_generated.cmake`.
2. Fix findings 1-3 (and the cheap 5 and 7). Put the revoke-failure rule in as a spec amendment (`amendments/001.md`,
   named in the ledger notes) or as an edit before the gate.
3. Re-check the E42 and m4 captures and the help captures against the new consent behaviour. Golden changes need
   explicit approval.
4. Targeted tests, then one batch gate on the exact merge SHA, then record MG-896.

Alternatively, re-scope it as a Round 8 F39 (consent/no-send) item that reuses this code. Owner choice; my default is
to finish it as MG-896.

## 2. feat/amend1207-a-f (42785c7f4)

`feat/mg-896-consent-store` is its ancestor. Beyond fe3154863 it has 94 commits and 93 changed files.

- **The 5 cherry `-` commits are all patch-equivalent on main:** 6356c3c03, ae52529c8, 641c1c642, 5ae976cb6 and
  42785c7f4 (amendment-queue items, the classification proposal, the MG-769 readiness draft, the PM disposition).
- **The other commits are merges of an old main and old group branches into this branch.** Those groups are
  MG-763/767/768/787/788, the resume prompts and the CLAUDE.md token share.
- **File check over all 93 files that differ from fe3154863:**
  - 59 files are byte-identical to main.
  - 31 match a blob in main's history (main has since moved on).
  - 3 are generated files: `evidence-release/cli.md`, `command-catalog.md`, `parity-map.json`.
- **Line check on those 3 generated files:** every added line is on main except 7, and all 7 are superseded on main.
  - The catalog counters ("minor 103", "Commands: 103") are now 138 on main.
  - Two description and answer-field lines were later extended on main:
    - "decision records of autonomous run N with the hash-chain check" now ends with "(--trace: ...)", at
      `command-catalog.md:14822`.
    - The auto run answer fields now include `guard` and `provider`, at `evidence-release/cli.md:1002`.

Conclusion: this branch holds nothing that is not either the MG-896 work or already on main. **Recommendation: delete
it** once the owner confirms `feat/mg-896-consent-store` is the branch kept for MG-896.

## 3. run/x38-regen (95e791ade)

Merge base 6d4cc7969. It has 11 docs commits from 2026-12-07 20:01 to 2026-12-08 08:48 EST. All of them are under
`docs/lab/engineering/rounds/round6/x38/`:

- **`run-plan.md` (174 lines):** the X38 regeneration plan for the MG-286, MG-375 and MG-642 corpus. It records:
  - the approvals: 80 USD on research's Evidence share, deviation item 23, owner 4A;
  - the build and binary copies: `out/x38-bin/6d4cc7969` with a sha256 manifest;
  - the fixed parameters: tuning prompts only, qwen3.8-27b at context 66048, claude-opus-5-5, maxRepairs 2, 6 tool
    iterations;
  - what each run folder records;
  - commands per source, the C33 dry-run worst cases, and the lead's spend-projection rule for claude-tools;
  - Phase A results, including the lead note about the duplicate finalize and the aborted duplicate MG-375 start.
- **`run_mg286_local.sh`, `run_mg375_local.sh` (bash):** they wrap `mg_qt_tests.exe real_validation bench|fullsong`.
  They check the LM Studio context read-only with curl on loopback and write to `.autonomy/evidence/MG-*/regen-*`.
- **`finalize.sh`:** writes run-meta.json, recomputes attempts, writes MANIFEST.sha256 and copies the folder to
  MidiGenesis-out. **`watch.sh`:** a progress and stall monitor.

What main already holds: the results record `docs/lab/round7/x38-verification-2026-12-08.md` (ed0cc1594, ed57f6ae1).
It covers 10 run folders and their manifests, the build split (6d4cc7969 for local, 17c4a82bd for Claude) and spend of
57.28 USD (58.73 with the item 25 partial run). MG-947 and MG-944 used the corpus (628769c47). The run plan and scripts
are not on main.

Findings:

- **The plan stops at Phase A.** The Claude runs of 2026-12-08 (183354Z..230710Z) appear only in the verification
  note. MG-642 (the Phase B real song) does not appear in the verification note's table, so whether it ran is not
  recorded on either side.
- **The scripts conflict with the tooling rule.** They are bash run scripts with hard-coded absolute paths in a docs
  folder, and they call `python -I out/x38-tools/attempts.py`. That Python helper is untracked (it lives in out/) and
  carries the offline recompute logic, so the recompute cannot be reproduced from the repository.
  - Repository tooling must be C++/CMake, and Python is allowed only in `scripts/experiments/`. As a historical
    record of what was run they are acceptable; as tooling they are not.
  - Round 8 F46 (native experiment kit) is the place for a reusable version.
- **finalize.sh writes asserted values, not measured ones.** It hard-codes `build_commit` 6d4cc7969 and a literal
  compiler string, but Phase B ran on 17c4a82bd. If finalize.sh produced the Phase B run-meta.json files, their
  `build_commit` field is wrong. The verification note's per-run build column must then have come from elsewhere.
  Research should confirm which value each folder's run-meta.json holds.
- **The cap wording differs.** The plan says "80 USD cap"; the verification note says "the 415 USD cumulative cap
  (item 25)". This is probably an owner amendment between the two; it should be stated once in the run record.

Recommendation: keep until slot-7 is released. After the window:

- Commit `run-plan.md` to main as the run record (docs only), with a short addendum: Phase B commands as run, MG-642
  outcome, cap amendment, and a pointer to the verification note.
- Put the four bash scripts and `attempts.py` beside the run folders in the private MidiGenesis-out repository (they
  are run artifacts), not on main.
- Then delete the branch.
- Docs count: one file in an engineering round folder that F43 will fold later.

## 4. origin/platform/macos-arm64 (fbbfb73fa)

All code is on main.

- **Last merge of main:** fa8784ca9 merged main 285dd7df1, which is an ancestor of main.
  `git diff 285dd7df1 fa8784ca9` outside `docs/lab/macos.md` is empty, so the merge result was main's tree plus the
  channel log.
- **Since then, 12 commits touch only two files:**
  - `cmake/MidiGenesisInstall.cmake` (MAC-CI-007, f731ba097) is now byte-identical to main (picked as
    a8bd4a5f7/227f74615).
  - `docs/lab/macos.md`.
- The 270 cherry `+` commits are MAC-* fixes that reached main under new commits. Their content is in main's tree.

`docs/lab/macos.md` delta:

- **Size:** main has 1,131 lines (124 KB); the branch has 3,380 lines (406 KB). About 2,250 lines are added and 7 are
  removed or reworded (the old "work in progress, not merged" status line and some superseded plan headings).
- **Content:** the channel record of 2026-12-07..09.
  - Toolchain and environment table (sanitized: no serial, UUID or account name).
  - Build, compiler, warning, link, test and runtime registers.
  - The MAC-SEC-001 Keychain design.
  - CI and packaging proposals.
  - Windows PM status boards, task lists and replies; the macos-ci run history up to the first fully green run
    (48220452268).
  - MAC-CI-007 (QSQLITE driver only).
  - PM status notes up to 2026-12-09 12:42 EST.
- **Sensitivity:** no secrets or credentials. The only home paths are `/Users/me` (a test fixture literal) and
  `/Users/...`, plus CI runner paths.
- **Owner-relevant content:** it repeats owner decisions verbatim (platform amendment, three-CI rule). Those are also on
  main in CLAUDE.md and the constitution.

Should it go to main at X06? It is a channel log, not product documentation. It would add a single 406 KB file to the
docs count, which has a 39-file maximum.

Recommendation: at X06, once the Mac session ends, do one ordinary merge of the branch into main. That makes the full
log part of main's history, so it stays reachable when the branch is deleted, with no archive and no tag. In the same
change, or in F43, replace `docs/lab/macos.md` on main with a short current macOS status (supported build, CI,
packaging, open blockers, MAC-SEC-001 state), or remove it. Until X06, keep the branch: it is the live channel.

## Needs the owner

1. **MG-896:** finish as MG-896 after X06 with the review fixes (default), or re-scope into Round 8 F39. Finding 1 (a
   silent failed revoke leaves consent live) is a consent-rule defect and should be fixed before any merge.
2. **Delete feat/amend1207-a-f** (no unique content).
3. **X38:**
   - whether `run-plan.md` plus an addendum goes to main as the run record, with the scripts and `attempts.py` kept in
     MidiGenesis-out;
   - research should confirm the `build_commit` in the Phase B run-meta.json files;
   - the 80 vs 415 USD cap wording.
4. **macos.md:** one history-preserving merge at X06, then a short status file or removal under F43 (default), or keep
   the branch indefinitely.
