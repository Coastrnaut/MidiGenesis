# Tasks: Album export never deletes the workspace or a folder it did not create (MG-4721)

**Input**: Design documents from `specs/4721-mg-4721-album-export-never-deletes-workspace/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: requested (spec FR-009, FR-010). Planted tests are written first and must fail (or show the loss) on the
current code before the fix.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [x] T001 Merge current main into the feature branch and confirm the line references of research.md still hold in src/cli_ws/ws_cli.cpp (681-695, 754, 1214-1217, 1402, 946, 2003-2010, 2257-2288) and src/cli/studio/studio_listen.cpp (586-587, 669); record any drift in research.md
- [x] T002 Review and tick every item of checklists/requirements.md and checklists/data-loss.md against spec.md, plan.md and contracts/; fix the spec or plan for any item that fails (done in the outside spec review 2026-12-25: 0 open boxes; CLAUDE.md "Review checklists before implement")

## Phase 2: Foundational

- [x] T003 Add `mg::overlapsDir(a, b)` (true when a is b, a lies inside b, or b lies inside a; links resolved as `isInsideDir`; case rule Insensitive on Windows, else `overlapCaseRule`: Exact only when `detail::caseAnswerAt` of both paths answers "two folders", no answer counts as one folder; research R1b) in include/midigenesis/core/paths.h, header-only, std::filesystem only (research.md R1, FR-002, FR-011)
- [x] T004 [P] Add unit cases for `overlapsDir` (equal, inside, holds, sibling with a shared prefix such as `ws` vs `ws2`, trailing separator, other case on Windows) in tests/core/util/file_io_check.cpp next to its existing `isInsideDir` cases (tests/reliability/paths/rel_paths.cpp also covers the helper)
- [x] T005 Add a helper that lists every file under a folder with its SHA-256 (use `mgh::sha256File`, as at line 460) in tests/scripts/album_cli_check.cpp; every planted case below records the workspace (and, for refusals, the target) before and after with it (FR-009)

## Phase 3: User Story 1 - An album export never deletes the workspace (P1) MVP

**Goal**: `album export` (and `export`, `candidate export`) refuse a target that is DIR, inside DIR or holds DIR, and `album export --overwrite` refuses a link target, before anything is touched.
**Independent Test**: ALB-047..ALB-050, ALB-053, ALB-054, ALB-056, ALB-058 in `workspace.album_cli`.

### Tests (write first; they must fail on current code)

- [x] T006 [US1] Add ALB-047 (`album export DIR --out <parent of DIR> --overwrite`: refused `ws.cli.inside_workspace`, file list and hashes under the parent unchanged) in tests/scripts/album_cli_check.cpp; run it against a copy of the workspace placed in its own parent folder under the test's work folder
- [x] T007 [US1] Add ALB-048 (link or junction to the parent of DIR; skipped with a printed reason when links cannot be made) in tests/scripts/album_cli_check.cpp
- [x] T008 [US1] Add ALB-049 and ALB-050 (DIR and its parent with other letter case) in tests/scripts/album_cli_check.cpp, deciding the expectation from the drive, not the platform name (research R6): when the other spelling names the same folder (`fs::exists` and `fs::equivalent`), require `ws.cli.inside_workspace` and nothing changed; otherwise require every file under DIR unchanged and nothing written inside DIR, remove any new differently cased folder the export made, and print "case rule checked: sensitive"
- [x] T009 [US1] Add ALB-053 (`export DIR --out <parent of DIR>/x.mid` still writes the file) and ALB-054 (a workspace copy inside a folder named `holder.mid`; `export DIR --out <holder.mid> --overwrite` refused `ws.cli.inside_workspace`, unchanged; the `.mid` name is needed because an extensionless target is refused as `ws.cli.usage` first, ws_cli.cpp:729-734) in tests/scripts/album_cli_check.cpp
- [x] T010 [US1] Add ALB-056 (FR-006, FR-009 d): a workspace copy inside a folder `holder`; `candidate export DIR --id any --out holder --overwrite` refused `ws.cli.inside_workspace` before the store is opened (no kept candidate needed), holder and the workspace unchanged, in tests/scripts/album_cli_check.cpp
- [x] T011 [US1] Add ALB-058 (FR-012, FR-009 f): `album export DIR --out <link or junction to a folder outside DIR> --overwrite` refused `ws.cli.exists` with the owner-wording link text, the link, the folder it points to and the workspace unchanged; printed skip where links cannot be made, in tests/scripts/album_cli_check.cpp
- [x] T012 [US1] Build and run `workspace.album_cli`; record in the converge notes that ALB-047, ALB-054, ALB-056 and ALB-058 fail on the unfixed code (expected: the holder or the link is accepted)

### Implementation

- [x] T013 [US1] Replace the local `insideDir` in src/cli_ws/ws_cli.cpp (681-695) with calls to `mg::overlapsDir` at the album export check (2003), song export (754) and candidate export (1402); keep one-way `isInsideDir` with the same case rule for `sameOrInside` (1214-1217) and restore (946) (research R1: import and restore never replace a folder)
- [x] T014 [US1] Add the "holds the workspace" refusal texts (owner wording, contracts/album-export-target.md) with code `ws.cli.inside_workspace` and the existing exit status in src/cli_ws/ws_cli.cpp
- [x] T015 [US1] In the album export target checks of src/cli_ws/ws_cli.cpp (2003-2010), refuse with `--overwrite` a target that is a symbolic link or a junction (`fs::symlink_status`, or a Windows junction reparse point) with `ws.cli.exists` and the owner-wording link text, before the session is opened (FR-012, research R5b)
- [x] T016 [US1] Run `workspace.album_cli`: ALB-021 and ALB-047..ALB-050, ALB-053, ALB-054, ALB-056, ALB-058 pass

## Phase 4: User Story 2 - An album export never deletes a folder it did not make (P1)

**Goal**: only run-owned folders are removed; the old target is restored on failure; a failed final removal is reported, not hidden.
**Independent Test**: ALB-051, ALB-052, ALB-055, ALB-057 in `workspace.album_cli`.

### Tests (write first)

- [x] T017 [US2] Add ALB-051 (plant `<out>.mgold/marker.txt` and `<out>.mgtmp0/marker.txt`, overwrite export: ok, markers unchanged, target holds exactly the album files) and ALB-052 (no `<out>.mgtmp-*` or `<out>.mgold-*` left) in tests/scripts/album_cli_check.cpp; record that ALB-051 fails on the unfixed code
- [x] T018 [US2] Add ALB-055 (Windows only, printed skip elsewhere): hold a file open inside the old target during an overwrite export so setting it aside fails; require `ws.cli.io` with "nothing was changed", the old target's files and `<out>.mgold/marker.txt` unchanged, the workspace unchanged and no `<out>.mgtmp-*` left (spec US2 scenario 2, FR-005) in tests/scripts/album_cli_check.cpp
- [x] T019 [US2] Add ALB-057 (FR-005, FR-009 e, SC-005; Linux and macOS, printed skip on Windows and when run as root): plant a sub-folder with its write permission removed inside the old target, overwrite export; require exit 0, the stderr notice and JSON `old_folder_kept` naming `<out>.mgold-<16 hex>`, that folder holding the old target's files with the same bytes, the target holding exactly the album files and the workspace unchanged; restore the permission and clean up afterwards (research R6), in tests/scripts/album_cli_check.cpp; record that it fails on the unfixed code (no notice, no `old_folder_kept`)

### Implementation

- [x] T020 [US2] Rewrite the replace in src/cli_ws/ws_cli.cpp (2257-2288) per contracts/album-export-target.md: temporary folder `<T>.mgtmp-<16 hex>` claimed with `fs::create_directory` (up to 8 tries, then `ws.cli.io` "no free name..." owner wording), set-aside `<T>.mgold-<16 hex>` checked absent before the rename, never remove a folder that existed before the run
- [x] T021 [US2] Implement the failure paths in src/cli_ws/ws_cli.cpp: failure moving into place renames the set-aside folder back and removes only the temporary folder; if the rename back fails nothing is removed and the owner-wording message names both folders; failure of the final removal returns 0 with the stderr notice and JSON `old_folder_kept`
- [x] T022 [US2] Run `workspace.album_cli`: ALB-021..ALB-029 and ALB-051, ALB-052, ALB-055, ALB-057 pass (or print their platform skip); the album bundle bytes are unchanged (ALB-023..ALB-025)

## Phase 5: User Story 3 - A listening key build keeps a person's staging folder (P2)

**Goal**: `studio listen packet` removes only the staging folder it made.
**Independent Test**: `listen.cli_packet` with a planted `<K>/staging/marker.txt`.

- [x] T023 [US3] Plant `${K}/staging/marker.txt` before the first successful packet build in tests/cli/studio/listen/listen_cli.cmake (PART=packet) and require its SHA-256 unchanged afterwards and the packet manifest as before; record that it fails on the unfixed code
- [x] T024 [US3] In src/cli/studio/studio_listen.cpp (586-587, 669) use a staging folder `<key-dir>/staging-<16 hex>` claimed with `fs::create_directory` after creating the key folder; remove it at the end and on every refusal after it was made; never touch other entries (contracts/listen-staging.md)
- [x] T025 [US3] Run `listen.cli_packet` and `listen.cli_unblind`: pass

## Phase 6: Polish and cross-cutting

- [x] T026 (gate 14, MG-1807 run 20261228T230637Z, test-product.log sha256 a774eb993d at b8af58b861: every named test and the whole product tier, 100% tests passed out of 5439; `closeout/box-verdicts-g14.md`, third batch, MET) Targeted tests (cycle-time rule 2) after the final `git merge main`, through the test token: `ctest --preset agent-ninja-release -R "^(workspace\.album_cli|workspace\.ws_cli_process|listen\.cli_.*)$" -j 8`, the test that runs tests/core/util/file_io_check.cpp (T004), and, because tests/ and CMake files changed, `ctest --preset agent-ninja-product`
- [x] T027 [P] Regenerate the generated lists if the CLI catalog or command texts are listed (tests/resources/generated/reference/cli/) in a separate last commit
- [x] T028 Write converge notes: which tests ran, which planted cases printed a platform skip and where they ran instead (ALB-048/058 links, ALB-055 Windows, ALB-057 Linux and macOS), that the planted tests failed before the fix, and the open owner items (OD-4721-1 reversible default: studio exact-case check out of scope, follow-up note; owner wording of the new texts)

## Dependencies

- T001 before everything; T003 before T013; T005 before T006-T011, T017-T019.
- US1 (Phase 3) before US2 (Phase 4): both edit src/cli_ws/ws_cli.cpp and tests/scripts/album_cli_check.cpp.
- US3 (Phase 5) is independent of US1/US2 (different files) and may run in parallel after Phase 2.

## Parallel examples

- T004 alongside T005-T011 (different files).
- Phase 5 (T023-T025) alongside Phases 3-4.

## Implementation strategy

MVP is US1 (the workspace can no longer be deleted). US2 then removes the `.mgold` loss and reports a kept old copy; US3
the listen staging loss. Commit after each phase.

## Evidence (logs in MidiGenesis-tmp/spec-handover/mg-4721/)

- T001: t001-line-check.log (merge of main b75329331c: already up to date; every cited line still holds).
- T003-T011, T013-T016, T017-T024: written test-first (commit "MG-4721 tests first"), then the fix. Red: plant-red.log
  (plants p1-p9 in that folder, applied by plant_run.sh, each turned its own case red: p1 ALB-047/048/050, p2 ALB-054,
  p3 ALB-056, p4 ALB-058 (and ALB-048), p5 ALB-051 (.mgold marker missing) and ALB-055, p6 ALB-051 (.mgtmp0 marker
  missing, marker.txt in the target), p8 listen.cli_packet (staging/marker.txt removed), p9 core.util_paths (the four
  "holds" rows); p7 (kept old copy hidden) is caught only by ALB-057, which runs on Linux and macOS and printed its
  skip here). Green: green1.log, green2.log and green-album-verbose.log (ALB-049/050 "case rule checked: insensitive",
  ALB-048/055/058 ran, ALB-057 printed its Windows skip).
- T012, T017, T019, T023 "fails on the unfixed code": shown with the plants above rather than a separate build of the
  unfixed tree (each plant restores one piece of the old behaviour); ALB-057's red needs a Linux or macOS run.
- J4721b (Phase 8 and 9), logs in the same folder, plants regenerated from the fixed tree by make_plants.py and applied by
  run2.sh / run3.sh. Green: green3.log (core.util_paths and workspace.album_cli passed; listen.cli_packet failed on a test
  ordering mistake, fixed in b59333d662), final-targeted2.log (27/27 targeted tests passed), green4.log (run3.sh).
  Red, round A (plant-red-a.log): p1 ALB-047/048/050/059, p2 ALB-054, p3 ALB-056, p4 ALB-058, p5/p6 ALB-051/052/055,
  p8 listen.cli_packet (staging/marker.txt and the same-named staging/A01_RASJET_A.wav removed), p10 ALB-061 (the
  sub-folder inside the workspace copy was renamed to inner.mgold), p9 the overlapsDir "holds" rows, p13/p14 the
  holdsByIdentity rows (same spelling and second paths; the sibling rows stayed green). Round B (plant-red-b.log): p11
  ALB-059 through the admin share (`\\localhost\C$\...`, ws.cli.io instead of the refusal), p16 ALB-060 (trailing
  separator: "The parameter is incorrect"). Round C (plant-red-c.log): p12 ALB-062 (`--out Z:\` on a subst drive gave
  ws.cli.io instead of ws.cli.usage); ALB-059's subst row ran (`subst Z:`). Coverage only, no red claim: T040's re-check,
  T036's failed-render guard, T032's same-spelling rows (also red under p13/p14, but a path-part check would pass them),
  T031's looksRemovable. ALB-057 printed its Windows skip (T029).

## Phase 7: Convergence

- [ ] T029 Run `workspace.album_cli` on Linux and macOS so ALB-057 runs (green on the fix, red with plant p7-kept-old-copy-hidden.patch) per FR-009 (e), SC-005 (partial)
- [x] T030 Review the "no free name" (8 tries, temporary and set-aside names) and "old folder could not be put back" paths of the album export in src/cli_ws/ws_cli.cpp against contracts/album-export-target.md and record the result in converge.md per FR-004, FR-005 (partial)
- [x] T031 Before the final removal, check (best effort, owner-write permission on every folder and file below it) that the set-aside old copy can be removed; if not, keep it whole and name it, in src/cli_ws/ws_cli.cpp (`looksRemovable`, commit 705952d5f1) per FR-005 and the reworded SC-005 (only the files under the protected sub-folder are promised). Coverage only: ALB-057 passes without it, so it is not this task's test (J4721b plant 5, N3)

## Phase 8: J4721 outside judge revision (clarifications 2026-12-25; implementation waits for research's confirmation)

**Goal**: close B1, B2, H3, M4-M6 and the plant fixes of MidiGenesis-tmp/research-r/J4721/report.md.
**Independent Test**: ALB-047..ALB-062 in `workspace.album_cli`, `listen.cli_packet`, `core.util_paths`.

### Tests (write first; each must fail on the code before its fix, shown by a plant patch in MidiGenesis-tmp/spec-handover/mg-4721/)

- [x] T032 [P] Add unit rows for `mg::holdsByIdentity` (missing target false; DIR itself, its parent and a grandparent true; a folder inside DIR true; a sibling false) in tests/core/util/file_io_check.cpp next to the overlapsDir rows (FR-002, research R1b). Coverage only: these rows use the same spelling, so a path-part check passes them too (J4721b plant 4); the identity proof is T044
- [x] T033 [US1] In tests/scripts/album_cli_check.cpp require `ws.cli.inside_workspace` for ALB-048 (already so) and add ALB-059: `album export <copy> --out <second path to its parent> --overwrite` through `\\localhost\<drive>$\...` on Windows (a `subst` drive as an extra row only: MSVC resolves it to the real path, so it passes without the identity check, J4721b plant 1), a bind mount on Linux only when run as root, else a printed skip; the test prints which form ran, and when the second path opens but `fs::equivalent` gives no answer the case fails, never skips; refused `ws.cli.inside_workspace`, every file under the planted folder unchanged (FR-009 g)
- [x] T034 [US2] In tests/scripts/album_cli_check.cpp make ALB-052 compare the whole entry list of `<out>`'s parent before and after the overwrite (FR-009, quickstart ALB-052), and add ALB-060: `album export DIR --out <out>/ --overwrite` (trailing separator) succeeds, the target holds exactly the album files and the parent's entry list is unchanged (FR-009 h)
- [x] T035 [US2] In tests/scripts/album_cli_check.cpp change ALB-057 so the old target T (an unchanged earlier export, FR-013) is itself write-protected, and require every old file of T with the same bytes in the folder named by `old_folder_kept` (FR-005, FR-009 e, SC-005, research R10); Linux and macOS only (T029)
- [x] T036 [US3] In tests/cli/studio/listen/listen_cli.cmake plant `${K}/staging/<first item name>` before the first successful build and require its bytes unchanged; in the failed-render case (listen.render_failed) plant `staging/marker.txt` in that key folder and require it unchanged and no `staging-*` folder left (FR-007, FR-010, US3 scenarios 2-3). The failed-render row is a guard, not a plant: the old code passed it too (J4721b plant 3)
- [x] T037 Confirm every planted folder of tests/scripts/album_cli_check.cpp sits under `work/mg4721`, so ALB-030's top-level check is not disturbed, and that SC-004's ALB-021..ALB-046 run unchanged before the MG-4721 block

### Implementation

- [x] T038 [US1] Add `mg::holdsByIdentity(t, dir)` to include/midigenesis/core/paths.h (header-only, std::filesystem only, both ways per J4721b N1: true when `fs::equivalent(t, a)` for a = DIR or any folder above it, or `fs::equivalent(b, DIR)` for b = the nearest existing folder of t or any folder above it; folders that do not exist are skipped; an unreadable answer for one pair is skipped) and refuse with it in the album export, export and candidate export checks of src/cli_ws/ws_cli.cpp with the existing "holds" owner texts (FR-002, research R1b)
- [x] T039 [US2] In src/cli_ws/ws_cli.cpp album export make T absolute and lexically normal with no trailing separator before every check and before deriving the `.mgtmp-`/`.mgold-` names; refuse a T with an empty file name (drive root) with `ws.cli.usage` and the owner-wording text "the target must name a folder, not the root of a drive; nothing was changed" (FR-002, R7, contract)
- [x] T040 [US2] In src/cli_ws/ws_cli.cpp re-check just before removing the set-aside copy with `holdsByIdentity(setAside, DIR)` (both ways); if it holds, keep it and name it as for a failed removal (FR-003, contract step 4). Coverage only: no planted case can swap a folder in between, so its plant stays green (J4721b plant 2); the unit rows of T044 cover the helper it calls
- [x] T041 Write plant patches for T038-T040 and the listen and ALB-052/057 test changes in MidiGenesis-tmp/spec-handover/mg-4721/ (identity check off, normalization off); each turns its own case red, then green with the fix. The re-check (T040), the listen failed-render guard (T036), the same-spelling rows (T032) and `looksRemovable` (T031) are coverage only and get no red claim (J4721b)
- [x] T042 Targeted tests through the test token: `workspace.album_cli`, `workspace.ws_cli_process`, `workspace.cli_option_*`, `test_ws_cli*`, `core.util_paths`, `core.r8_reliability_paths_*`, `listen.cli_*`; record skips (ALB-057 on Windows, ALB-059 where no second path can be made)
- [x] T043 Rerun speckit-converge and update converge.md (owner wording, skips, open items: T026 product suite, T027 generated lists, T029 Linux/macOS)

## Phase 9: J4721b re-check (clarifications 2026-12-25 "outside judge re-check J4721b"; implement right away)

**Goal**: close N1 (a second path to a folder inside DIR), the drive-root test and the plant fixes of
MidiGenesis-tmp/research-r/J4721/report-b.md.
**Independent Test**: ALB-059, ALB-061, ALB-062 in `workspace.album_cli`; the second-path rows of `core.util_paths`.

### Tests (write first; each must fail on the code before its fix, shown by a plant patch in MidiGenesis-tmp/spec-handover/mg-4721/)

- [x] T044 [P] [US1] In tests/core/util/file_io_check.cpp add `holdsByIdentity` rows through a second path on Windows (`\\localhost\<drive>$\...` of a scratch DIR): the second path of DIR's parent holds DIR, the second path of a folder inside DIR holds (is inside) DIR, the second path of a sibling does not; print a skip when the admin share cannot be opened, fail when it opens but `fs::equivalent` gives no answer (FR-002, J4721b N1, plant 4)
- [x] T045 [US1] In tests/scripts/album_cli_check.cpp add ALB-061: `album export <copy> --out \\localhost\<drive>$\...\<copy>\<existing sub-folder> --overwrite` refused `ws.cli.inside_workspace`, every file under the planted folder unchanged; printed skip off Windows or when the admin share cannot be opened (FR-009 i, J4721b N1)
- [x] T046 [US2] In tests/scripts/album_cli_check.cpp add ALB-062: map a free drive letter with `subst` to a scratch folder under `work/mg4721`, run `album export <copy> --out X:\\ --overwrite`, require `ws.cli.usage` and the scratch folder unchanged, remove the mapping afterwards; printed skip off Windows or when no letter is free (FR-009 j, J4721b plant 6)

### Implementation

- [x] T047 [US1] In include/midigenesis/core/paths.h make `holdsByIdentity` walk upward from the target too (T038's both-ways definition) and use it in src/cli_ws/ws_cli.cpp for album export, the re-check before the final removal, and export and candidate export (the file target's nearest existing folder) (FR-002, FR-003, FR-006, J4721b N1)
- [x] T048 Write plant patches for N1 (upward walk off: ALB-061 and the T044 inside row red) and normalization off for the drive root (ALB-062 red) in MidiGenesis-tmp/spec-handover/mg-4721/; each red with its own failure, then green
- [x] T049 Targeted tests through the test token as T042, plus ALB-059/061/062 printed forms and skips recorded in converge.md

## Phase 10: Music's review and the re-check J4721c (lead decision, clarifications 2026-12-25)

**Goal**: `--overwrite` replaces only an unchanged earlier export (FR-013); a target that appears without `--overwrite` is
refused (FR-014); the listen name-exhaustion text; no subst mapping left behind.
**Independent Test**: ALB-063..ALB-068 in `workspace.album_cli`; ALB-057 on Linux and macOS.

### Tests (write first; each red with its plant)

- [x] T050 [US2] In tests/scripts/album_cli_check.cpp add ALB-063 (an old export plus `mix.wav`, and a second row with five extra files that must name three and say "and 2 more"), ALB-064 (an exported `.mgl` edited), ALB-065 (`manifest.json` removed) and ALB-066 (a `.git` file in the target), each `album export --overwrite` refused `ws.cli.exists`, every file under the target unchanged; and ALB-067 (an unchanged old export replaced, target = album files only, entries beside it unchanged) (FR-013, FR-009 k-o, SC-006)
- [x] T051 [US2] In tests/scripts/album_cli_check.cpp add ALB-068: start `album export` without `--overwrite` to a new name through `mgh::Session` with `MG_TEST_ALBUM_EXPORT_GATE=<file>`, wait for `<file>.waiting`, create the target with a marker, create `<file>`, require `ws.cli.exists`, the marker unchanged and no `<target>.mgtmp-*` left (FR-014, research R9)
- [x] T052 [US2] In tests/scripts/album_cli_check.cpp clear, at the start of the Windows second-path block, any subst drive whose target lies under the test's own `work/mg4721` folder (read from `subst` output), so a run killed by a timeout leaves no mapping for the next run; never touch another mapping

### Implementation

- [x] T053 [US2] In src/cli_ws/ws_cli.cpp add the FR-013 check (`manifest.json` of schema `mg.album.export/1`, every entry of T at any depth a listed top-level file with a matching `sha256File`, offenders sorted, three named and the rest counted) to the album export checks before the workspace is opened, and run it again at the replace step before T is set aside; owner-wording refusals of contracts/album-export-target.md
- [x] T054 [US2] In src/cli_ws/ws_cli.cpp at the replace step refuse `ws.cli.exists` with the existing text when T exists and `--overwrite` was not given, after removing only the temporary folder; add the test-only pause `MG_TEST_ALBUM_EXPORT_GATE` (write `<file>.waiting`, wait up to 30 s for `<file>`) after the checks, read only when set (FR-014)
- [x] T055 [P] [US3] In src/cli/studio/studio_listen.cpp refuse `listen.io` "no free name for the build's own staging folder in the key folder; nothing was written" when no staging name is free after 8 tries (contracts/listen-staging.md)
- [x] T056 Plant patches p17 (FR-013 check off: ALB-063..066 red), p18 (FR-014 re-check off: ALB-068 red) in MidiGenesis-tmp/spec-handover/mg-4721/, each red with its own failure, then green; T055 is coverage only (8 taken random names cannot be planted)
- [x] T057 Targeted tests through the test token as T042, verbose album run showing "ALB-059 form: admin share", "ALB-061 form: admin share", "ALB-062 form: subst", ALB-063..068, and the holdsByIdentity second-path rows (no "rows skipped" note)
- [x] T058 Rerun speckit-converge and update converge.md (owner wording list with the new texts, skips, open items T026, T029)
- [x] T059 [P] Renew the generated lists (`cmake -P cmake/regen_generated.cmake` through the build token) in a separate last commit
- Evidence J4721c (MidiGenesis-tmp/spec-handover/mg-4721/): green5.log (built from ad746650d1 sources: workspace.album_cli,
  listen.cli_packet and core.util_paths passed; ALB-059 "form: admin share" and "form: subst Z:", ALB-061 "form: admin
  share", ALB-062 "form: subst Z:", ALB-057 printed skip on Windows) for T035 (Windows skip only; the POSIX run is T029),
  T050-T055; plant-red-d.log for T056: with p17, p17b and p18 applied, workspace.album_cli failed only on ALB-063 (both
  rows), ALB-064, ALB-065, ALB-066 and ALB-068, each with its own message; ALB-067 and every older case stayed green.
  T052 found no leftover mapping to remove in these runs (it prints a note when it removes one). T055 is covered by
  review only (eight taken random names cannot be planted without a product hook).
- T049, T057: final-targeted3.log (after run5 restored the committed sources and rebuilt): 27/27 passed (workspace.album_cli,
  workspace.ws_cli_process, workspace.cli_option_*, test_ws_cli*, core.util_paths, core.r8_reliability_paths_*,
  core.util_run_bounded_*, listen.cli_*), with "ALB-059 form: admin share", "ALB-059 form: subst Z:", "ALB-061 form: admin
  share", "ALB-062 form: subst Z:" and no "rows skipped" note from core.util_paths. T043, T058: converge.md.

## Phase 11: The Mac's locked-file case and .DS_Store (J4721d, clarifications 2026-12-25)

**Goal**: the set-aside copy is removed all or nothing, or the removed and kept files are named (FR-015, FR-005); a
top-level `.DS_Store` does not count against an unchanged export (FR-013).
**Independent Test**: ALB-069..ALB-072 in `workspace.album_cli` (ALB-071 on the Mac).

### Tests (write first; each red with its plant)

- [x] T060 [US2] In tests/scripts/album_cli_check.cpp add ALB-069 (Windows: the test opens one old file with `CreateFileW` share read and write only, holds it through `album export --overwrite`) and ALB-070 (Windows: `icacls` deny `(DE)` for `*S-1-1-0` on one old file and `(DC)` on the old folder, removed by the test before its clean-up): exit 0, the album in place, `old_folder_kept` named, no `old_files_removed`, every old file with its bytes under the kept name (FR-015 q, r; SC-005)
- [x] T061 [US2] In tests/scripts/album_cli_check.cpp add ALB-071 (macOS: `chflags(UF_IMMUTABLE)` on one old file, cleared before clean-up; Linux and Windows print a skip) with the same expectations (FR-015 s)
- [x] T062 [US2] In tests/scripts/album_cli_check.cpp add ALB-072: a top-level `.DS_Store` beside an unchanged old export is replaced; beside `mix.wav` it is refused with both files unchanged (FR-013, FR-015 t)

### Implementation

- [x] T063 [US2] Declare `mg::platform::removeFolderWhole(const std::filesystem::path&)` returning removed and kept names and whether the folder is gone in include/midigenesis/core/platform.h
- [x] T064 [P] [US2] Implement it in src/platform/platform_windows.cpp: open every entry with `DELETE` and full sharing and `FILE_FLAG_OPEN_REPARSE_POINT`, mark each with `FileDispositionInfo`; on any open or mark failure clear every mark and close: nothing removed; then `RemoveDirectoryW`; report names still present (research R11)
- [x] T065 [P] [US2] Implement it in src/platform/platform_posix.cpp: `lstat` every entry and the folder (macOS `st_flags` with `UF_IMMUTABLE | SF_IMMUTABLE | UF_APPEND | SF_APPEND`; Linux `FS_IOC_GETFLAGS` with `FS_IMMUTABLE_FL | FS_APPEND_FL`, `ENOTTY`/`EOPNOTSUPP` = no flags), `access(folder, W_OK | X_OK)`; any hit or a non-regular entry keeps the folder whole; else unlink in name order, stop at the first failure, then `rmdir` (research R11)
- [x] T066 [US2] In src/cli_ws/ws_cli.cpp replace `looksRemovable` and `removeTree(old)` with `removeFolderWhole`; print the owner-wording part-removed notice and add `old_files_removed` to the JSON when some old files were removed (contracts/album-export-target.md); skip a top-level regular `.DS_Store` in `notAnUnchangedExport` (FR-013)
- [ ] T067 Plant patches p21 (the call replaced by `remove_all` with no checks: ALB-069/070 red on Windows, ALB-071 red on the Mac) and p22 (`.DS_Store` counted: ALB-072 red) in MidiGenesis-tmp/spec-handover/mg-4721/; each red with its own failure, then green; builds only after gate 6 (lead)
- [x] T068 Targeted tests through the test token as T057 after gate 6, plus `core.*platform*` tests of the touched platform files
- [x] T069 Mac: `workspace.album_cli` on platform/macos-arm64 or the Mac drop, ALB-057 and ALB-071 lines (the lead relays it)
- [x] T070 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md is the rerun, with wording, skips and open items) Rerun speckit-converge and update converge.md (new owner wording, skips, open items)
- [x] T071 [US2] In tests/scripts/album_cli_check.cpp add ALB-073: a file added to the set-aside copy during the removal pause keeps the copy whole, the file with its bytes (FR-016, research S1)
- [x] T072 [US2] In src/cli_ws/ws_cli.cpp run `notAnUnchangedExport` on the set-aside copy just before `removeFolderWhole`; a failure keeps it whole and named (FR-016)
- [ ] T073 Plant p23 (the S1 check off: ALB-073 red) with T067

## Phase: the Mac run at 723199c306 (FR-017, FR-012 trailing separator)

- [x] T074 [US2] In tests/scripts/album_cli_check.cpp add ALB-082 (a set-aside copy missing 3 of its 8 listed files is not put back, named with "3 of the 8", its 6 files unchanged, a whole album written) and ALB-083 (no manifest.json: not put back, named, unchanged) (FR-017)
- [x] T075 [US2] In tests/core/util/file_io_check.cpp add ALB-084 as `core.util_remove_folder_link` (the album check does not link the platform seam): `removeFolderWhole` given a link written as `link/` (and `link\` on Windows) refuses it as a link, the folder behind it keeps its file (FR-012)
- [x] T076 [US2] In src/cli_ws/ws_cli.cpp put the only set-aside copy back only when every file its manifest.json lists is there; otherwise print the owner-wording note with the missing count, or the no-manifest note, and go on (FR-017)
- [x] T077 [P] [US2] In src/platform/platform_windows.cpp and src/platform/platform_posix.cpp cut a trailing separator from the folder path at the start of `removeFolderWhole` (FR-012)
- [ ] T078 Plant patches p30 (the completeness check off: ALB-082 red), p31 (the trailing-separator cut off: ALB-084 red on macOS and Linux) and p32 (the no-manifest note not printed: ALB-083 red) in MidiGenesis-tmp/spec-handover/mg-4721/ (p30-put-back-incomplete.patch, p31-trailing-separator-followed.patch, p32-no-manifest-silent.patch; there is no plants subfolder); written, not run
- [x] T079 Red run before T076/T077 and green run after, through the test token: `workspace.album_cli` and the other MG-4721 tests; logs in MidiGenesis-tmp/spec-handover/mg-4721/

## Phase: the first outside reading of 12-28, findings 2, 3 and 5 (36e3411452 tests, bf9b1a1734 code)

- [x] T080 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, album_cli_check.cpp 1060-1120; red in spec-handover/mg-4721/red-findings.log at 36e3411452 with its parent's src; workspace.album_cli Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] In tests/scripts/album_cli_check.cpp add ALB-078 (T swapped for a link or junction to a byte-identical copy between the second check and the set-aside: refused with the link sentence, the link and the copy unchanged, no run-owned folder left) and ALB-079 (the set-aside folder swapped for such a link between the third check and the final removal: the album exported, the link kept and named, the copy whole); each skipped with a printed reason where links cannot be made (FR-012, FR-009 x and y)
- [x] T081 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, ALB-080 and ALB-081 red in red-findings.log, workspace.album_cli Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] In tests/scripts/album_cli_check.cpp add ALB-080 (Windows: the put-back of a set-aside copy fails because a file in it is held open: the refusal comes with the leftover notice, which names the other leftover too) and ALB-081 (Windows: a set-aside copy in other letter case, `EXPORT.mgold-<16 hex>` beside `--out export`, is named) (FR-009 z and aa; MG-4458 FR-001 and FR-002)
- [x] T082 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, studio_album_export_check.cpp 471-486, ALB-S5 red in red-findings.log, core.r6_studio_album Passed in gate 14, MG-1807 run 20261228T230637Z) [US2] In tests/cli/studio/album_export/studio_album_export_check.cpp add ALB-S5 (Windows and macOS: a listed file saved under other letter case on a drive that ignores case is refused as changed and kept) (MG-4478)
- [x] T083 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, platform_windows.cpp ~207-225 and platform_posix.cpp ~188-225; ALB-078/079 red then green in gate 14, MG-1807 run 20261228T230637Z) [P] [US2] In src/platform/platform_windows.cpp and src/platform/platform_posix.cpp make `removeFolderWhole` refuse a folder that is itself a link or junction and hold it while it removes (Windows: a handle with `FILE_FLAG_OPEN_REPARSE_POINT` and no share-delete, its reparse tag checked; POSIX: `lstat`, then `open(O_NOFOLLOW|O_DIRECTORY)` with dev/ino compared and `unlinkat` through that handle) (FR-012, FR-015)
- [x] T084 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, checked by ALB-078, red at 36e3411452's parent src, green at bf9b1a1734 in green-findings.log and in gate 14, MG-1807 run 20261228T230637Z) [US2] In src/cli_ws/ws_cli.cpp check FR-012 again right before T is renamed to its set-aside name (same refusal, nothing changed) (FR-012)
- [x] T085 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, checked by ALB-080/081, red at 36e3411452's parent src, green at bf9b1a1734 in green-findings.log and in gate 14, MG-1807 run 20261228T230637Z) [US2] In src/cli_ws/ws_cli.cpp print the leftover notice also when the put-back of a set-aside copy is refused, and name a leftover whose target name differs only in letter case where the drive ignores case (MG-4458 FR-001 and FR-002)
- [x] T086 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, checked by ALB-S5, red at 36e3411452's parent src, green at bf9b1a1734 in green-findings.log and in gate 14, MG-1807 run 20261228T230637Z) [US2] In src/cli/studio/studio_album_export.cpp count a file whose name differs only in letter case from a listed name, and that is the same file, as changed (MG-4478)
- [x] T087 (`closeout/box-verdicts-g14.md`, third batch, outside reader at b8af58b861: MET, red-findings.log header "red run at the tests commit 36e3411452 with src of its parent", ALB-078/079/080/081 and ALB-S5 fail, each with its own message; green-findings.log "green run at bf9b1a1734", 66 of 66) Red run at 36e3411452 (src of its parent) and green run at bf9b1a1734, through the test token: red-findings.log (ALB-078, ALB-079, ALB-080, ALB-081 and ALB-S5 fail, each for its own reason) and green-findings.log (66 of 66), in MidiGenesis-tmp/spec-handover/mg-4721/

## For the reader: test changes after a run (the Mac run at 723199c306)

- b18578c5b5, after the first red build: ALB-084 moved from tests/scripts/album_cli_check.cpp to
  tests/core/util/file_io_check.cpp as `core.util_remove_folder_link`; the album check does not link the platform code
  (platform.h was not found). Its checks are unchanged. 19113c4e84, before any run: it accepts either platform's refusal
  (both say "never followed"; POSIX says "symbolic link", Windows "link or junction").
- af7254f354, after the first green run: ALB-082 and ALB-083 find the named folder by its name instead of by the test's
  spelling of the whole path (the program prints the native path). The sentence they check is unchanged.
- ALB-084 is green on Windows before and after the fix (Windows already refused "link\" and "link/"). Red and green are shown
  on Linux with the real platform_posix.cpp: C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/wsl-alb084-red.log (the file
  behind the link removed) and wsl-alb084-green.log (refused, nothing removed); the Mac's run is the macOS proof.
- Logs: red-mac.log, green-mac.log (ALB-082/083 path spelling), green-mac2.log (70 of 70), green-mac-album-verbose.log
  (skips ALB-071 and ALB-057 only), in C:/GIT/MidiGenesis-tmp/spec-handover/mg-4721/.

## Phase 12: Convergence

- [ ] T088 Run `core.util_remove_folder_link` (ALB-084) and `workspace.album_cli` (ALB-078, ALB-079, ALB-082, ALB-083) on Linux and macOS at the gate-12 candidate and keep the logs in MidiGenesis-tmp/spec-handover/mg-4721/: ALB-084's red exists only as a WSL stand-alone call, and the Mac last built 723199c306, before 23798604c5 changed src/platform/platform_posix.cpp, per FR-012 and FR-017 (partial)
