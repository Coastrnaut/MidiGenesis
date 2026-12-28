# Converge: MG-4721

Record of the speckit-converge runs of 2026-12-25 on feat/mg-4721-album-export-safe (the last one after Music's review
and research J4721c: FR-013, FR-014, the listen exhaustion text, ALB-057 protecting T, the subst clean-up). It covers the findings, what each
requirement rests on, and the open items. Built and run in the mac-tests worktree on Windows. Logs are in
MidiGenesis-tmp/spec-handover/mg-4721/: green1.log, green2.log, green-album-verbose.log and plant-red.log (first round);
plant-red-a.log, plant-red-b.log, plant-red-c.log and final-targeted2.log (J4721b); green5.log, plant-red-d.log and
final-targeted3.log (J4721c). Plants (`*.patch`) are made from the committed sources by make_plants.py and applied by
run2.sh, run3.sh and run5.sh.

## Findings (speckit-converge)

| ID | Gap | Severity | Source | Evidence | Task |
|----|-----|----------|--------|----------|------|
| F1 | partial | MEDIUM | FR-009 (e), SC-005 | ALB-057 and plant p7 run only on Linux and macOS. On Windows the test prints its skip. | T029 (open: needs a Linux or macOS run) |
| F2 | partial | LOW | FR-004, FR-005 | There is no planted test for the "no free name" refusal or the "old folder could not be put back" refusal. The random names and two failing renames in a row cannot be planted without a product hook. | T030: reviewed below |
| F3 | partial | HIGH | SC-005, FR-005 | `remove_all` removes what it can before it fails, so the kept folder would hold only part of the old copy. | T031: fixed (`looksRemovable` check before the final removal) |

Last run: no new findings, so tasks.md was left unchanged; the remaining work is already tasks T026, T027, T029 and
T056-T059. Checked: FR-001..FR-014, SC-001..SC-005, US1-US3 scenarios, research R1-R6, and Constitution I-VII. The core stays
Qt-free: the helper is header-only std::filesystem in paths.h. The link test uses the platform seam
`isLinkOrReparsePoint`.

## Requirements

| Item | Entry point | Test | State |
|---|---|---|---|
| FR-001 | ws_cli.cpp album export `holdsDir` before anything is opened | ALB-047, ALB-048, ALB-050 | passes; red with p1 |
| FR-002 | paths.h `overlapsDir` / `overlapCaseRule` (links resolved; case ignored on Windows, and elsewhere when either drive ignores case or cannot tell) | core.util_paths overlapsDir rows; ALB-049/050 "case rule checked: insensitive" | passes; red with p9 |
| FR-003 | album export replace: only `<T>.mgtmp-<16 hex>` and `<T>.mgold-<16 hex>` from this run | ALB-051, ALB-052 | passes; red with p5 and p6 |
| FR-004 | temporary name claimed with `create_directory` (8 tries); set-aside name checked absent before the rename | ALB-052 (no run-owned folder left) | passes; the no-free-name refusal was reviewed (T030) |
| FR-005 | failure at set-aside or move-in puts the old target back and removes only the temporary folder; a failed final removal is named (stderr notice, JSON `old_folder_kept`) | ALB-055 (Windows), ALB-057 (POSIX) | ALB-055 passes, red with p5; ALB-057 skipped on Windows (T029) |
| FR-006 | `export` and `candidate export` use `holdsDir` before the store is opened | ALB-053, ALB-054, ALB-056 | passes; red with p2 (054) and p3 (056) |
| FR-007 | studio_listen.cpp `staging-<16 hex>`, removed at the end and on every refusal (RunOwnedFolder) | listen.cli_packet (marker kept; packet and key equal across two builds) | passes; red with p8 |
| FR-008 | owner wording marked (below) | none | done |
| FR-009 | tests/scripts/album_cli_check.cpp `mg4721Cases`: every file and SHA-256 under the watched folder before and after | ALB-047..ALB-058 | (a)-(d), (f) pass; (e) Linux/macOS only (T029) |
| FR-010 | tests/cli/studio/listen/listen_cli.cmake PART=packet | listen.cli_packet | passes; red with p8 |
| FR-011 | no Qt or network in paths.h; no new script language | build | holds |
| FR-012 | album export `--overwrite` refuses a link or junction target (`ws.cli.exists`) | ALB-058 (a junction or link was made here, not skipped) | passes; red with p4 |
| FR-013 | ws_cli.cpp `notAnUnchangedExport`: every entry of T at any depth a top-level file listed in `manifest.json` (`mg.album.export/1`) with a matching SHA-256; run before the workspace is opened and again just before T is set aside | ALB-063 (mix.wav; five extras: three named, "and 2 more"), ALB-064, ALB-065, ALB-066, ALB-067 | passes; red with p17 and p17b (ALB-063..066; ALB-067 stays green) |
| FR-014 | ws_cli.cpp replace step: T exists and no `--overwrite` gives `ws.cli.exists` with the existing text, after removing only the temporary folder; test pause `MG_TEST_ALBUM_EXPORT_GATE` read only when set | ALB-068 (the appearing T is a first export to the same name, so FR-013 alone would let it go) | passes; red with p18 |

## T030 review (FR-004, FR-005)

- Temporary folder: `create_directory` returning false with no error means the name is taken, and the next random
  name is tried. A real error refuses with the existing "cannot create a temporary export folder: <reason>". After 8
  taken names the command refuses with the owner-wording text, and nothing has been created.
- Set-aside name: the command takes the first of 8 random names whose `symlink_status` is `not_found`. When the status
  cannot be read, that name is not used, so the command refuses rather than risk a clash. When no name is free, it
  removes only its own temporary folder and refuses with the kept pattern "cannot replace the existing folder: no free
  name to set it aside; nothing was changed".
- Moving the new album into place fails: the old target is renamed back. If that rename also fails, nothing is
  removed and the owner-wording text names both folders. Otherwise only the temporary folder is removed and the kept
  text "cannot move the export into place; nothing was changed" is shown.
- Final removal: it runs only when every folder and file below the set-aside copy can be changed by its owner
  (T031). When it is not run, or it fails, the copy is named in the notice and in `old_folder_kept`.

## Owner wording (FR-008; contracts/album-export-target.md)

The owner may reword these without a new id:

- album export, target holds the workspace (`ws.cli.inside_workspace`): "the target folder holds the workspace; an
  export never replaces the folder of the song it exports, so choose a folder outside it. Nothing was changed"
- `export` and `candidate export`, target holds the workspace (`ws.cli.inside_workspace`): "the target holds the
  workspace; choose a path outside it. Nothing was written"
- album export `--overwrite` onto a link (`ws.cli.exists`): "the target is a link; an export never replaces a link or
  the folder it points to, so choose a real folder or a new name. Nothing was changed"
- no fresh temporary name (`ws.cli.io`): "no free name for a temporary export folder next to the target; nothing was
  changed"
- the old folder could not be put back (`ws.cli.io`): "cannot move the export into place, and the old folder could
  not be put back: it is now '<set-aside name>' and the new album is in '<temporary name>'; nothing was deleted"
- the old copy was kept (stderr notice, exit 0): "warning: the album is exported; the old folder could not be removed
  and is kept as '<set-aside name>'"
- album export, target is a drive root (`ws.cli.usage`, J4721b): "the target must name a folder, not the root of a
  drive; nothing was changed"
- album export `--overwrite`, target is not an unchanged earlier export (`ws.cli.exists`, FR-013): "the target folder is
  not an unchanged album export: <up to three names> and <N> more are not files it wrote, or were changed since; an
  export replaces only an unchanged earlier export. Nothing was changed"
- album export `--overwrite`, no readable manifest (`ws.cli.exists`, FR-013): "the target folder has no readable album
  manifest (manifest.json), so it is not an earlier export; an export replaces only an unchanged earlier export.
  Nothing was changed"
- album export, target appeared without `--overwrite` (`ws.cli.exists`, FR-014): reuses the existing text "the target
  folder already exists and was not changed; pass --overwrite to replace it" (not new wording)
- listen, no free staging name (`listen.io`, J4721c): "no free name for the build's own staging folder in the key
  folder; nothing was written" (before, it said "cannot create the key folder", which is kept for a real error)
- Not in the contract's list, but built on its kept pattern "cannot replace the existing folder: <reason>; nothing was
  changed": the reason "no free name to set it aside".

## Skips, deviations and open items

- Printed skips on Windows: ALB-057, which needs Linux or macOS; it is never counted as passed here (T029). To find it,
  look in the output of `workspace.album_cli` on Linux or macOS CI (or the Mac) for the lines starting "ALB-057"; it now
  write-protects T itself (research R10) and must show every old file with the same bytes in `old_folder_kept`.
- Second-path rows (ALB-059, ALB-061, ALB-062 and the holdsByIdentity rows of core.util_paths) print the form they
  used ("form: admin share ..." or "form: subst Z:") and print a skip only when the share or a subst drive cannot be
  opened; green5.log and final-targeted3.log (27/27 targeted tests passed after the plants were removed) show "ALB-059 form: admin share", "ALB-059 form: subst Z:", "ALB-061 form: admin share" and
  "ALB-062 form: subst Z:". No Windows sharing or security setting was changed. At the start of the block the test
  removes only subst mappings that point under its own work folder (left by a run killed by a timeout).
- J4721c plants: only the new plants p17, p17b (FR-013 off at both call sites) and p18 (FR-014 off) were run after the
  last product change. The earlier plants (p1-p16) were red in plant-red-a/b/c.log; the code they plant was not
  changed after those runs, and with build-token waits of 25-30 minutes a full rerun did not fit before the report.
  ALB-048 and ALB-058 made a link here and ran. ALB-055 ran.
- The red runs used plants, not a build of the unfixed tree. Each plant restores one piece of the old behaviour, and
  each turned its own case red (plant-red.log). p7 is caught only by ALB-057, which needs a Linux or macOS run.
- Lead default (reversible): the one-way `insideDir` used by import and restore now calls the shared `mg::isInsideDir`
  with the FR-002 case rule (research R1). On a case-sensitive Linux drive it now compares case exactly, where before
  it always lowered case. Like the shared helper, it also treats a path through a dangling link as outside.
- CHK034 (FR-013) and CHK035 (FR-014) in checklists/data-loss.md are open for research's review.
- T027 (generated lists) is the separate last commit.
- T026: `agent-ninja-product` was not run. The build token refuses a full agent build (exit 5), and the product suite
  needs every target, so it is left to the gate. The targeted tests ran: workspace.album_cli, workspace.ws_cli_process,
  workspace.cli_option_*, core.util_paths, core.r8_reliability_paths_* and listen.cli_*.
- OD-4721-1 (reversible lead default): the studio's exact-case inside-project checks are out of scope. A follow-up
  note is in spec.md under Assumptions.

## Run of 2026-12-28 (T070, after the Mac run at 723199c306 and the two outside readings)

Read on feat/mg-4721-album-export-safe-g12 after af7254f354 and the spec round of the second outside reading (25fc0ddf6c).
Nothing was built or run for this record; the logs named are those of the runs before it, in
MidiGenesis-tmp/spec-handover/mg-4721/.

### Findings (speckit-converge)

| ID | Gap | Severity | Source | Evidence | Task |
|----|-----|----------|--------|----------|------|
| F4 | partial | MEDIUM | FR-012, FR-017, SC-005 | ALB-084 (`core.util_remove_folder_link`) passes on Windows before and after the fix; its red exists only as a WSL stand-alone call (wsl-alb084-red/green.log). The Mac last built 723199c306, before 23798604c5 changed platform_posix.cpp. | T088 (new) |
| F5 | partial | MEDIUM | FR-009 (e), SC-005 | ALB-057 has no Linux run; the macOS row ran at 723199c306 (the Mac's note of 2026-12-28 03:39 EST in docs/lab/macos.md on platform/macos-arm64: "ALB-057 and ALB-071 really ran"). | T029 (open) |
| F6 | partial | LOW | FR-015, FR-016 | Plants p21, p22 and p23 are written, not run (they need the owner's yes). | T067, T073 (open) |
| F7 | partial | LOW | T026 | `agent-ninja-product` is left to gate 12. | T026 (open) |

Checked: FR-001..FR-017, SC-001..SC-005, US1-US3 scenarios, the edge cases, research R1-R11 and S1, and Constitution
I-VII (the core stays Qt-free; the platform seam holds the link and removal code). No contradicting or unrequested code was
found.

### Requirements added or changed since the first record

| Item | Entry point | Test | State |
|---|---|---|---|
| FR-012 (re-check, link refusal, trailing separator) | ws_cli.cpp: the link check again right before T is renamed; platform_windows.cpp / platform_posix.cpp `removeFolderWhole`: a trailing separator is cut, a folder that is itself a link or junction is refused and held while its files are removed | ALB-078, ALB-079 (red-findings.log, green-findings.log), ALB-084 (Windows green; WSL red/green) | passes on Windows; Linux and macOS at the candidate (T088) |
| FR-015 | `removeFolderWhole` all or nothing (Windows marks every file first; POSIX checks every flag first) | ALB-069, ALB-070, ALB-071 (macOS), ALB-072 | passes on Windows; ALB-071 ran on the Mac at 723199c306 |
| FR-016 | ws_cli.cpp: `notAnUnchangedExport` on the set-aside copy just before the removal | ALB-073 | passes; plant p23 written (T073) |
| FR-017 | ws_cli.cpp: the only set-aside copy goes back only when every file its manifest.json lists is there (`albumListedFiles`) | ALB-082, ALB-083 (red-mac.log, green-mac2.log: Windows runs named after the Mac findings) | passes; plants p30-p32 written |
| FR-009 (z), (aa) (MG-4458 rules) | ws_cli.cpp: the leftover notice also when the put-back is refused; a leftover in other letter case is named | ALB-080, ALB-081 (Windows) | passes |

### Owner wording added since the first record (contracts/album-export-target.md)

- the old copy stopped part way (FR-015, J4721d): "warning: the album is exported; the old folder could not be removed whole
  and is kept as '<set-aside name>': <N> of its files were removed (<up to three names> and <M> more) and <K> are kept"
- a set-aside copy not put back, files missing (FR-017): "note: the earlier album set aside as '<set-aside name>' is not put
  back: <N> of the <M> files its manifest.json lists are missing, so it is kept where it is"
- a set-aside copy not put back, no manifest (FR-017): "note: the earlier album set aside as '<set-aside name>' is not put
  back: it has no readable manifest.json, so it is not known to be whole; it is kept where it is"
- the link check right before the rename (FR-012) reuses the existing link sentence; no new words.

### Skips and open items

- Printed skips on Windows: ALB-057 and ALB-071 (green-mac-album-verbose.log). ALB-078 and ALB-079 print a skip only where
  links cannot be made; on Windows they made a junction and ran.
- Mac point 2 (a macOS "deny delete" access rule can stop the removal part way) is outside this spec and was sent to
  MG-5283; the outside reading notes that MG-5283 is not yet in the ledger (the lead allocates it).
- The test changes after a run are listed for the reader at the end of tasks.md.
