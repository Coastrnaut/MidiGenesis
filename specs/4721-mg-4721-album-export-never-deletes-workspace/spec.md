# Feature Specification: Album export never deletes the workspace or a folder it did not create

**Feature Branch**: `spec/high-4720-4721` (ledger id MG-4721, spec folder `specs/4721-mg-4721-album-export-never-deletes-workspace`)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4721 (severity HIGH, lost work). `midigenesis_ws album export DIR --out FOLDER --overwrite` can delete the
workspace DIR and any folder named `FOLDER.mgold`. Audit every other folder replace and recursive removal in the CLI
programs and fix the unsafe ones.

## Background (facts at main b75329331c)

- `album export` checks its target once, before anything is opened: `insideDir(target, DIR)`
  (`src/cli_ws/ws_cli.cpp:2003-2004`). `insideDir` (`src/cli_ws/ws_cli.cpp:681-695`) walks the parts of DIR and returns
  true only when the target is DIR or lies under it. When the target is shorter than DIR (the target holds DIR, for example
  the parent folder of DIR), it returns false at `:688`, so the target passes.
- With `--overwrite` and an existing target folder, the export writes the album into a temporary sibling folder
  `<target>.mgtmpN` (`:2259-2271`). It then removes any `<target>.mgold` (`:2274-2275`), renames the target to
  `<target>.mgold` (`:2276`), renames the temporary folder to the target (`:2282`) and finally removes `<target>.mgold` with
  `removeTree` (`:2288`; `removeTree` is `fs::remove_all`, `:1973-1976`). When the target holds DIR, the workspace goes with
  `<target>.mgold`. Whether the rename is stopped by the open workspace store depends on the platform (Windows may refuse to
  rename a folder that holds an open file; Linux and macOS do not), so the fix must not depend on it.
- `<target>.mgold` is removed at `:2275` without checking that this run made it, and before the rename at `:2276` can fail.
  When that rename fails the command says "nothing was changed" (`:2278-2279`), but the person's `<target>.mgold` is already
  gone.
- The temporary name loop (`:2261-2264`) picks the first `<target>.mgtmpN` that does not exist (N below 100) and then creates
  it with `fs::create_directory`, which returns false when the folder appeared in between, so the command refuses rather than
  writing into someone else's folder (`:2265`). It is not exclusive in name only after 100 taken names.
- `insideDir` lowers the case of every part on every platform (`:689-691`). A shared helper with the same containment rule and
  an explicit case rule exists: `mg::isInsideDir` and `mg::caseRuleAt` (`include/midigenesis/core/paths.h:64-77, 94-131`).

### Audit of other folder replaces and recursive removals in src/cli_ws and src/cli

| # | Place | What it removes | Verdict |
|---|-------|-----------------|---------|
| 1 | `midigenesis_ws export` (song file and `.mgarchive`), `candidate export` (`ws_cli.cpp:754-761, 785, 1402-1418, 901-909`) | Writes one file through the atomic writer (`src/core/project.cpp:116-133` -> `src/platform/platform.cpp:281-295`) or the archive writer, which refuses a target that is not a file (`src/workspace/archive.cpp:328-330`). No folder is ever removed or renamed. | Safe |
| 2 | `midigenesis_ws import` undo (`ws_cli.cpp:1268, 1271` at b4bb65af43) | The target folder only when this run created it; otherwise the entries of a target that had to be empty. | Safe |
| 3 | `midigenesis_ws restore` (`ws_cli.cpp:933-960`) | Nothing removed here; restore writes into a new workspace through the workspace library. | Safe |
| 4 | Studio dry-run scratch (`src/cli_ws/studio_host.cpp:87-93, 132-139`) | A folder with a fresh random name in the temporary folder; `create_directories` returning false (already there) refuses. | Safe |
| 5 | `studio reproduce` archive unpack (`src/cli/studio/studio_reproduce.cpp:141-159`) | `temp/mg-reproduce-<new revision id>` on every way out; the id is new in this process. | Low risk, kept as is |
| 6 | `studio album export` and the other studio outputs (`src/cli/studio/studio_album_export.cpp:113-132, 373-410, 1300-1311`) | Write files into an existing folder; remove only files they wrote in this run. No folder is removed. | Safe (see the note under Assumptions on its case rule) |
| 7 | **`studio listen packet`** (`src/cli/studio/studio_listen.cpp:606, 689` at b4bb65af43; before the fix 586-587, 669) | `<key-dir>/staging` with `fs::remove_all`. The staging folder is made with `create_directories`, which accepts one that already exists; the key folder is only checked for `key.json` and `provenance.json` (`:335-336`). A person's own `staging` folder in the key folder is deleted. | **Unsafe: in scope** |
| 8 | **`album export`** (`ws_cli.cpp:2023-2369` at b4bb65af43; before the fix 2003-2004, 2273-2288) | The target's old copy and any `<target>.mgold`. | **Unsafe: in scope**; after the fix only run-owned folders and an unchanged earlier export (FR-013, every entry a listed file with a matching hash) are removed, and without `--overwrite` nothing existing is replaced (FR-014) |

## Clarifications

### Session 2026-12-25

Autonomous run (lead decision, reversible): each question is answered with a documented default, the conservative option
where data could be lost.

- Q: Does "the target contains the workspace" include a target that is a link (or a junction) to a folder that holds DIR? → A: Yes. The containment check resolves existing links the same way for both paths before comparing, as `mg::isInsideDir` does, so a link to a parent of DIR is refused like the parent itself.
- Q: On which drives is case ignored when comparing the target with DIR? → A: On Windows always (as today); on other platforms wherever the drive itself treats two spellings as one folder (the existing per-folder case rule). The check may refuse more, never less: when in doubt it ignores case.
- Q: What happens to old `<target>.mgold` and `<target>.mgtmpN` folders left by earlier versions of the command? → A: They are left alone. The command never removes or renames a folder it did not create in this run, and it picks set-aside and temporary names that do not exist yet.
- Q: For `studio listen packet`, is a pre-existing `staging` folder in the key folder refused, or worked around? → A: Worked around: the render staging folder gets a fresh name this run creates exclusively, inside the key folder; it is removed at the end only because this run made it. A pre-existing `staging` folder and its files are never touched. Nothing the packet writes changes.
- Q: Does this feature also change the studio's own inside-project check, which compares case exactly (`studio_album_export.cpp:111`, `studio_core.cpp:387`)? → A: No. That check guards file writes, not removals, and changing it may refuse folders that work today. It is recorded as an open owner decision with a suggested follow-up id.

### Session 2026-12-25 (outside spec review)

Answered by the outside judge with reversible lead defaults, the conservative option where data could be lost.

- Q: With `--overwrite`, what happens when the album target T is itself a link (or junction) to a folder outside the workspace? → A: Refused before anything is opened, with `ws.cli.exists` and a new owner-wording text: the command never renames or removes a link or the folder it points to. The person names a real folder or a new name. (A link whose folder holds DIR is already refused under FR-001.)
- Q: Is OD-4721-1 (the studio's exact-case inside-project check) part of this feature? → A: No (reversible lead default OD-4721-1): out of scope here, with a follow-up note in Assumptions; the owner may pull it in or give it its own id.

### Session 2026-12-25 (outside judge J4721)

Findings of the outside judge (MidiGenesis-tmp/research-r/J4721/report.md: B1, B2, H3, M4-M6), answered with reversible lead
defaults, the conservative option where data could be lost.

- Q: Must the export also refuse a target that names the workspace's folder or a folder above it under another path that compares differently by name (a bind mount, a UNC or admin-share path, a mapped or `subst` drive)? → A: Yes (B1). Besides comparing path parts, the export refuses when the target is the same folder (folder identity, as the file system reports it) as DIR or any folder above DIR. Just before the set-aside old copy is removed, the same identity check runs again on it; if it is DIR or a folder above DIR it is kept and named, never removed.
- Q: When the final removal of the set-aside old copy fails, what does the command promise about the old files? → A: Only that it names the folder that holds what is left of the old copy (B2). A failed removal may already have removed some of the old files; the person asked for them to be replaced, so the album export is still complete (exit 0). The planted test keeps every old file under the protected sub-folder and requires only those.
- Q: What does "the case rule cannot be read" mean for the containment check? → A: The drive gives one of three answers (H3): two spellings name one folder, they name two folders, or no answer. Case is compared exactly only when the drives of both paths answer "two folders"; no answer counts as "one folder" (case ignored). With the identity check of B1 this is a second safeguard.
- Q: How is a target written with a trailing separator (`--out out/`) or with `.` and `..` parts handled? → A: It is made absolute and normalized (the trailing separator and `.`/`..` parts removed) before any check and before the temporary and set-aside names are derived, so those folders always sit beside the target, never inside it (M6). A target that names no folder after normalizing (the root of a drive) is refused with `ws.cli.usage` and an owner-wording text, nothing changed.
- Q: Which folders may the export rename or remove, and how fresh is the set-aside name? → A: The target T itself (the folder the person named with `--overwrite`) is renamed to the set-aside name and removed once the new album is in place; that is the overwrite the person asked for (M4). Every other folder that existed before the run is never renamed or removed. The set-aside name is a fresh random name checked to be absent immediately before the rename; it is not claimed exclusively (M5). Remaining risk, stated: on Linux and macOS a folder that appears under that 64-bit random name between the check and the rename is replaced only if it is empty (nothing is lost); on Windows a rename never replaces a folder.

### Session 2026-12-25 (outside judge re-check J4721b)

Findings of the re-check (MidiGenesis-tmp/research-r/J4721/report-b.md: N1, the M5 note, N3), answered with reversible lead
defaults, the conservative option where data could be lost.

- Q: Must the export also refuse a target that is DIR or lies inside DIR when it is named through another path (a UNC or admin-share path, a mapped drive, a bind mount), so the path parts show no overlap? → A: Yes (N1). The folder identity check walks both ways: the command refuses when DIR or any existing folder above DIR is the same folder as T, and also when T or any existing folder above T is the same folder as DIR. The same two-way walk runs in the re-check just before the set-aside copy is removed, and in `export` and `candidate export` for their file targets. A folder whose identity the file system cannot answer for counts as "maybe the same" only in tests: the planted second-path case fails when the identity answer is missing, it is never skipped.
- Q: Does the edge case "a set-aside or temporary name is taken between choosing and creating it" promise more than FR-004? → A: No (M5 note). It now says the command never writes into or removes a folder it did not create, other than the empty-folder case of FR-004 (on Linux and macOS a rename may replace an empty folder that appeared under the set-aside name).
- Q: What does the check before removing the set-aside copy promise? → A: It is a best-effort pre-check (N3): the copy is removed only when every folder and file in it may be changed by its owner (the owner-write permission); otherwise it is kept whole and named. A folder owned by another user, or a file held open on Windows, can still make the removal stop part way; FR-005 covers that outcome (the folder holding what is left is named). (Replaced by the J4721d answer below: the removal goes through FR-015.)

### Session 2026-12-25 (lead decision after Music's review and research's re-check J4721c)

Music's review found two data-loss faults and research's re-check (MidiGenesis-tmp/research-r/J4721/report-c.md) asked for
small fixes. Answered with reversible lead decisions; the first replaces the M4 answer above ("the target T itself may be
replaced").

- Q: What may `--overwrite` replace? → A: Only an unchanged earlier album export. Before anything is created, renamed or removed, the command refuses unless every entry in T, at any depth, is a file listed in T's `manifest.json` (schema `mg.album.export/1`: each track's `mgl` and `mid` file with its `mgl_sha256` and `mid_sha256`) whose SHA-256 matches; `manifest.json` itself is the only exception. A folder inside T, a link, any other file (a `mix.wav`, a `.git` file), an edited listed file, or a missing, unreadable or foreign manifest is refused with `ws.cli.exists`; the refusal names up to three entries and says how many more there are, and every byte and name is left unchanged. A listed file that is missing from T is not a reason to refuse (nothing of the person's would be lost). The check runs again just before T is set aside.
- Q: What happens when no `--overwrite` was given and the target appears after the first check? → A: Refused with `ws.cli.exists` and the existing text, nothing changed: the replace step checks the flag again, not only whether T exists, so a second export to the same new folder never removes the first.
- Q: How is a failed final removal planted now that T may hold only exported files? → A: ALB-057 removes the owner-write permission from T itself (holding only the exported files); renaming T within its parent still works, removing its files does not, so the best-effort pre-check keeps the copy whole and every old file keeps its bytes under the named set-aside folder.
- Q: What does `studio listen packet` say when no fresh staging name can be claimed? → A: Its own owner-wording text, `listen.io` "no free name for the build's own staging folder in the key folder; nothing was written", not "cannot create the key folder".

### Session 2026-12-25 (lead decision after the Mac run at 7d4177fc14, J4721d)

The Mac found that with one old file locked in the Finder (`chflags uchg`), `--overwrite` removed 8 of 9 old files and still
said the old folder "is kept", because the pre-check read only the write permission. Answered with reversible lead
decisions; research's reading of the ledger texts (MidiGenesis-tmp/research-r/JPEND/J.md) was checked at the tip.

- Q: How is the set-aside old copy removed so that a locked or held file never leaves it part removed and reported as kept? → A: Through one platform-seam call (FR-015). Windows: every entry is opened for deletion and marked for deletion first; when any open or mark fails (a file open without share-delete, a deletion denied by an ACL, a read-only file), every mark is cleared and nothing is removed, so the copy stays whole. macOS and Linux: every file and the folder are checked first for the immutable and append-only flags (macOS UF_IMMUTABLE, SF_IMMUTABLE, UF_APPEND, SF_APPEND; Linux the immutable and append-only attributes) and for write access to the folder; any hit keeps the copy whole. If a removal still fails part way, it stops at once, and the notice and the JSON name exactly which old files were removed and which are kept.
- Q: Does a `.DS_Store` file count against an unchanged export? → A: No. A `.DS_Store` file at the top level of T is ignored by the FR-013 check (the Finder writes one when the folder is opened). A refused folder is never touched, its `.DS_Store` included; a replaced one is removed with the old copy. Lead follow-up (reversible): the check uses MG-4915's shared `notAsWritten` (include/midigenesis/core/written_folder.h, taken unchanged from e73f3d183e) with its system-file rule, so Windows' `Thumbs.db` and `desktop.ini` are ignored the same way.
- Q: Must the set-aside copy be checked once more right before it is removed? → A: Yes (research S1, relayed by the lead): the FR-013 check runs on the set-aside copy just before the removal; a file added or changed between the second check and the move keeps the copy whole and named (FR-016).
- Q: Which of research's ledger-text findings (J.md) does MG-4721 cover at its tip? → A: Met at the tip: a person's `mix.wav` beside the manifest stops the export (FR-013); a folder that contains the workspace is refused (FR-001); a failed put-back names both folders and never says "nothing was changed" (FR-005); a target that appears without `--overwrite` is refused (FR-014). Left to MG-4458, built next on this branch: a stop between the two moves that leaves the only old copy under its set-aside name (it must be found, named and put back, never removed unasked), and the lock and second check of the swap. Changed files written by `studio album export` are MG-4478.

### Session 2026-12-28 (lead after the Mac run at 723199c306)

The Mac ran the real program: an export with `--overwrite` whose final removal of the old copy stopped after 3 of 9 files
(one file could not be deleted) kept the other 6 under the set-aside name, with the right notice. Once the new folder was
moved away, the next export put those 6 back as the album and said nothing about the 3 missing files. A power cut during the
removal leaves the same state. Answered with reversible lead decisions.

- Q: When may a stopped export's set-aside copy be put back as the album? → A: Only when it holds every file its
  manifest.json lists, each unchanged (FR-017). A copy with any listed file missing, or with no readable manifest, is never
  put back: it is kept where it is, named with how many listed files are missing (or that it has no readable manifest), and
  the export goes on as for a missing target. The sentence is owner wording (contracts/album-export-target.md).
- Q: Do the other users of the FR-013 check need the same completeness rule? → A: No. The `--overwrite` check of T, its
  repeat just before T is set aside, and the FR-016 check before the final removal decide whether a folder may be replaced
  or removed; a folder that lost some of its own files still holds nothing a person wrote, so replacing or removing it loses
  no work. Only the put-back presents a folder as the album, so only the put-back needs it whole.
- Q: How does the removal call treat a folder path written with a trailing separator? → A: The trailing `/` (and `\` on
  Windows) is cut first, so a link or junction written as `link/` is refused like `link` and never followed (FR-012). Locked
  folders on macOS that the check beforehand does not see ("may not be deleted" access rules) are MG-5283, not this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - An album export never deletes the workspace (Priority: P1)

A person exports the album of workspace DIR and, by mistake, names as `--out` a folder that holds DIR (its parent folder, a
link to it, or DIR spelled with other letter case), and passes `--overwrite`. The export refuses before it touches anything,
says why, and every file of the workspace is unchanged.

**Why this priority**: this deletes the whole song workspace with its history; nothing can bring it back.

**Independent Test**: through the real `midigenesis_ws`, export with `--out` set to the parent of DIR and `--overwrite`;
hash every file under DIR and under the parent before and after; the command refuses with `ws.cli.inside_workspace` and all
hashes and the list of files are the same.

**Acceptance Scenarios**:

1. **Given** a workspace DIR with an album and its parent folder P, **When** the person runs `album export DIR --out P
   --overwrite`, **Then** the command refuses with `ws.cli.inside_workspace`, a non-zero exit status and a message that says
   the target holds the workspace and nothing was changed, and every file under P (DIR included) has the same bytes and no
   file or folder was added or removed.
2. **Given** the same workspace, **When** `--out` is DIR itself or a folder inside DIR, **Then** the command refuses as today
   and nothing changes.
3. **Given** a Windows drive, **When** `--out` names DIR or its parent with other letter case, **Then** the command refuses
   in the same way and nothing changes.
4. **Given** a link (or junction) that points at a folder holding DIR, **When** `--out` names the link, **Then** the command
   refuses and nothing changes.

---

### User Story 2 - An album export never deletes a folder it did not make (Priority: P1)

A person already has a folder named `<target>.mgold` (or `<target>.mgtmp0`) next to the target, perhaps from an older export
or for their own use. They export over the target with `--overwrite`. The new album replaces the old target, and their
`<target>.mgold` folder and its files are still there, byte for byte.

**Why this priority**: today that folder is removed even when the export then fails and says nothing was changed.

**Independent Test**: plant `<target>.mgold/marker.txt` and `<target>.mgtmp0/marker.txt`, export with `--overwrite`; the
target holds exactly the new album files and both markers are unchanged.

**Acceptance Scenarios**:

1. **Given** an existing target folder and a folder `<target>.mgold` holding `marker.txt`, **When** the person exports with
   `--overwrite`, **Then** the export succeeds, the target holds exactly the album files, and `<target>.mgold/marker.txt`
   has the same bytes.
2. **Given** the same folders, **When** the export fails while setting the old target aside or while moving the new album
   into place, **Then** the old target is back under its own name with the same files, `<target>.mgold` is unchanged, and
   only folders this run created are gone.
3. **Given** a successful overwrite, **When** it ends, **Then** no folder made by this run is left next to the target, and
   no folder that existed before is missing.

---

### User Story 3 - A listening key build keeps a person's staging folder (Priority: P2)

A person builds a listening packet into a key folder that already holds a folder named `staging` of their own. The build
renders into a staging folder it makes for itself and removes only that one; their `staging` folder stays.

**Why this priority**: the same class of loss (a folder the command did not make is removed), in a less common place.

**Independent Test**: through the listen packet test, plant `<key-dir>/staging/marker.txt`, build a packet; the packet and
key are as before and the marker is unchanged.

**Acceptance Scenarios**:

1. **Given** a key folder holding `staging/marker.txt` and no key, **When** the person runs `studio listen packet` with that
   key folder, **Then** the packet and key are written as before and `staging/marker.txt` has the same bytes.
2. **Given** a build that fails while rendering, **When** it stops, **Then** the person's `staging` folder is unchanged and
   the build's own staging folder is gone.
3. **Given** the person's `staging` folder holds a file with the same name as a rendered item, **When** the build succeeds,
   **Then** that file keeps its bytes.

### Edge Cases

- The target is DIR with a trailing separator, or DIR written with `..` parts: refused as today (same folder).
- The target is written with a trailing separator (`--out out/ --overwrite`): normalized first, so the temporary and
  set-aside folders are made beside it, never inside it, and nothing inside the old target is removed before the new album
  is in place.
- The target is the root of a drive: refused with `ws.cli.usage`, nothing changed.
- The target names DIR or a folder above DIR through another path (a bind mount, a UNC or admin-share path such as
  `\\localhost\c$\...`, a mapped or `subst` drive): refused by the folder identity check (FR-002).
- The target names a folder inside DIR (or DIR itself) through another path, such as `\\localhost\c$\...\DIR\store`: refused
  by the folder identity check walking upward from the target (FR-002), before anything inside DIR is renamed or removed.
- The target is a link to DIR, to a folder inside DIR, or to a folder that holds DIR: refused (links are resolved before comparing).
- The target is a link (or junction) to a folder that neither holds nor lies inside DIR, with `--overwrite`: refused with
  `ws.cli.exists` before anything is opened; neither the link nor the folder it points to is renamed, removed or written
  (FR-012). Without `--overwrite` an existing target is refused as today.
- Old `<target>.mgold` or `<target>.mgtmpN` folders from earlier versions: left alone, never removed or renamed.
- The target does not exist yet and its name would lie inside DIR or hold DIR: refused before any folder is created.
- The parent of the target does not exist: refused as today (`ws.cli.io`), nothing created.
- A set-aside or temporary name is taken between choosing and creating it: the command picks another fresh name, or refuses
  with nothing changed; it never writes into or removes a folder it did not create, other than the empty-folder case of
  FR-004 (on Linux and macOS a rename may replace an empty folder that appeared under the set-aside name).
- Over 100 old `<target>.mgtmpN` folders exist: the command still finds a fresh name (the names are not limited to 0..99),
  or refuses with nothing changed.
- With `--overwrite`, T holds anything an earlier export did not write (a `mix.wav`, a sub-folder, a `.git` file), an edited
  exported file, or no readable manifest: refused with `ws.cli.exists`, every byte and name unchanged (FR-013).
- With `--overwrite`, one old file is locked (macOS `chflags uchg`), held open without share-delete or denied deletion by
  an ACL (Windows), or read-only (Windows): the album is exported and the old copy is kept whole and named (FR-015).
- T holds a top-level `.DS_Store` besides an unchanged export: replaced; besides anything else: refused, the `.DS_Store`
  kept (FR-013).
- Without `--overwrite`, T appears after the first check (another program or a second export): refused with
  `ws.cli.exists`, untouched (FR-014).
- The final removal of the set-aside old target fails (a file in it is open or a folder in it is protected): the new album is
  in place, what is left of the old copy stays under its set-aside name, and the command names that folder (no silent
  leftover). Some old files may already be gone.
- A stopped export's only set-aside copy lacks some of the files its manifest.json lists (its removal stopped part way, or
  the power was cut during it), or has no readable manifest: it is not put back; it is kept where it is and named with how
  many listed files are missing, and the export goes on as for a missing target (FR-017).
- The final removal is given a set-aside folder written with a trailing separator that is a link or junction: refused like
  the link without it, nothing behind it touched (FR-012).
- A case-sensitive drive where DIR and a differently cased target are two folders: the target is not refused for case alone;
  the test states which rule it checked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis_ws album export DIR --out T` MUST refuse when T is DIR, lies inside DIR, or holds DIR (DIR lies
  inside T), before any workspace is opened and before any folder is created, renamed or removed. The refusal changes
  nothing on disk.
- **FR-002**: The comparison in FR-001 MUST resolve existing links in both paths before comparing, and MUST ignore letter
  case on Windows and wherever the drive treats two spellings as one folder. The drive's answer has three values (one
  folder, two folders, no answer); case is compared exactly only when the drives of both paths answer "two folders" (refuse
  more, never less). In addition, when T exists, the command MUST refuse when T is the same folder as DIR or any folder
  above DIR by folder identity (as the file system reports it), and MUST refuse when T or any existing folder above T is the
  same folder as DIR, so another path to DIR, to a folder above it or to a folder inside it (a bind mount, a UNC or
  admin-share path, a mapped or `subst` drive) is refused too. T is made absolute and normalized (trailing separator, `.`
  and `..` removed) before any check; a T that names no folder after that (the root of a drive) is refused with
  `ws.cli.usage`.
- **FR-003**: The album export MUST never remove or rename a folder it did not create in the same run, other than the target
  T itself when it is an unchanged earlier export (FR-013), which with `--overwrite` is renamed to the set-aside name and
  removed after the new album is in place. A folder
  named `<target>.mgold`, `<target>.mgtmpN` or anything else beside T that existed before the run MUST be left with the
  same files and bytes, whether the run succeeds or fails. Just before the set-aside copy is removed, the command MUST check
  again, both ways (FR-002), that it is not DIR, a folder above DIR or a folder inside DIR (folder identity); if it is, it
  MUST keep and name it. It then checks the copy once more as an unchanged export (FR-016) and removes it all or nothing
  through FR-015; a copy that is itself a link or junction is never followed (FR-012), and anything else keeps it whole and
  named. (The earlier best-effort owner-write pre-check was replaced by FR-015 and FR-016 in J4721d.)
- **FR-004**: The folder that receives the new album MUST be a fresh name that this run claims exclusively (it creates the
  folder and fails if the name exists). The name the old target is set aside under MUST be a fresh random name checked to
  be absent immediately before the rename (not claimed exclusively; on Linux and macOS a folder appearing under that name
  in between is replaced only if empty, on Windows never). Both names derive from the normalized T and sit beside it. If no
  fresh name can be found, the command MUST refuse with nothing changed.
- **FR-005**: When setting the old target aside or moving the new album into place fails, the command MUST put the old target
  back under its own name, remove only the folders this run created, and say that nothing was changed. When the final
  removal of the set-aside old copy does not remove all of it (FR-015), it MUST say the export is complete, name the folder
  that holds the old copy, and, when some old files were removed, name exactly which were removed and which are kept
  (stderr notice; JSON `old_folder_kept` and `old_files_removed`). It never calls a part-removed copy simply "kept".
- **FR-006**: The same containment check (FR-001, FR-002) MUST be used by `midigenesis_ws export` and `candidate export` for
  their file targets, so a file target that holds the workspace is refused with the same code before anything is written.
  (Today these write files only and cannot remove a folder; this keeps one rule across the commands.)
- **FR-007**: `studio listen packet` MUST render into a staging folder it creates exclusively under a fresh name and MUST
  remove only that folder, after a successful build and after a failed one; a pre-existing `staging` folder (or any other
  folder) in the key folder MUST be left unchanged, including a file in it with the same name as a rendered item.
  The packet, the key and their hashes MUST be the same as before for the same inputs. When no fresh staging name can be
  claimed it MUST refuse with `listen.io` and the owner-wording text "no free name for the build's own staging folder in the
  key folder; nothing was written".
- **FR-008**: New or changed refusal and notice texts of this feature MUST be marked owner wording in the plan and contracts
  (the owner may reword them without a new id). The code `ws.cli.inside_workspace` and its exit status are kept for the
  album export refusal.
- **FR-009**: Planted tests through the real `midigenesis_ws` (extending `workspace.album_cli`) MUST cover: (a) `--out` the
  parent of DIR with `--overwrite`, (b) a pre-existing `<target>.mgold` (and `<target>.mgtmp0`) holding a marker that
  survives an overwrite export, (c) `--out` DIR and its parent spelled with other letter case. Each MUST hash every file under
  the workspace folder before and after and require the same bytes and the same list of files, and a refusal MUST also leave
  the target unchanged. They MUST also cover: (d) `candidate export DIR --out H --overwrite` where H is a folder that holds a
  copy of the workspace (FR-006): refused with `ws.cli.inside_workspace`, H and the workspace unchanged; (e) a successful
  overwrite export whose final removal of the set-aside old copy fails (FR-005), with T (an unchanged earlier export)
  write-protected: exit 0, the notice names the kept folder, the JSON reports `old_folder_kept`, the kept folder holds
  every old file with the same bytes, and the target holds exactly the album files; (f) an overwrite export whose target is
  a link to a folder outside DIR (FR-012): refused, the link and its folder unchanged; (g) `--out` a second path to the
  parent of DIR (`\\localhost\<drive>$\...` on Windows, which the path-part check cannot see through; a `subst` drive as an
  extra row; a bind mount when run as root on Linux): refused `ws.cli.inside_workspace`, unchanged; the test prints which
  form ran, and when the second path opens but the file system gives no identity answer for it the case fails (it is not
  skipped); (h) `--out <target>/ --overwrite` (a trailing separator): the export succeeds, the
  target holds exactly the album files, and the entries beside the target are the same before and after; (i) `--out` a second path
  (`\\localhost\<drive>$\...`) to an existing folder inside the workspace copy, with `--overwrite`: refused
  `ws.cli.inside_workspace`, every file unchanged (N1); (j) `--out` the root of a `subst` drive mapped to a scratch folder,
  with `--overwrite`: refused `ws.cli.usage`, the scratch folder unchanged. A link to the
  parent of DIR is refused with `ws.cli.inside_workspace` (FR-001 runs before FR-012). After an overwrite the entries of
  the target's parent folder MUST be exactly those before the run (no run-owned folder left). Planted folders sit under a
  sub-folder of the test's work folder. A case that needs links, a second path or a removal failure the platform cannot
  plant (for example (e) on Windows, or a run as an administrator or root) MUST print why it was skipped; it is never
  counted as passed there. They MUST also cover the leftover rules of MG-4458 FR-001 and FR-002 (outside reading of 12-28,
  findings 5a and 5b), on Windows: (z) ALB-080, the put-back of a stopped export's set-aside copy fails (a file in it is
  held open): the refusal comes with the leftover notice, which names the other leftover too; (aa) ALB-081, a set-aside
  copy in other letter case (`EXPORT.mgold-<16 hex>` beside `--out export`) is named. Cases (x) and (y) are ALB-078 and
  ALB-079 (FR-012), (u) is ALB-073 (FR-016) and (v) and (w) are ALB-082 and ALB-083 (FR-017).
- **FR-010**: Planted tests through the real `studio listen packet` (the `listen.cli_packet` test) MUST show that a
  pre-existing `<key-dir>/staging/marker.txt` survives a successful build, that a pre-existing staging folder survives a
  build that fails while rendering (US3 scenario 2), and that a file in the person's staging folder with the same name as
  a rendered item keeps its bytes.
- **FR-011**: The core library MUST stay free of Qt and network code; no new scripting language or script is added.
- **FR-013**: With `--overwrite`, `album export` MUST replace T only when T is an unchanged earlier album export: every entry
  in T at any depth is a file listed in T's `manifest.json` (schema `mg.album.export/1`, each track's `mgl` and `mid` with
  `mgl_sha256` and `mid_sha256`) with a matching SHA-256, `manifest.json` itself and a top-level `.DS_Store`, `Thumbs.db` or
  `desktop.ini` file being the only other entries allowed (those system files are ignored, not checked; MG-4915's shared
  rule).
  Otherwise, and when the manifest is missing, unreadable or of another schema, it MUST refuse with `ws.cli.exists` before
  anything is created, renamed or removed, naming up to three entries and how many more there are (owner wording,
  contracts/album-export-target.md). The check MUST run again just before T is set aside. Planted tests (FR-009): (k) an
  old album plus `mix.wav`, (l) an edited exported file, (m) a missing manifest, (n) a `.git` file (a worktree root), each
  refused with every file unchanged; (o) an unchanged old album still replaced; the run's own temporary and set-aside
  folders sit beside T and never inside it, so they cannot trip the rule.
- **FR-014**: Without `--overwrite`, a target that appears after the first check MUST be refused at the replace step with
  `ws.cli.exists` and the existing text, and left untouched. Planted test (FR-009 p): the test creates T while the export
  waits after its checks (a test-only pause set by the environment variable `MG_TEST_ALBUM_EXPORT_GATE`, which the real
  program ignores unless set).
- **FR-016** (research S1, J-code.md): After the old folder is set aside and before it is removed, the FR-013 check MUST
  run on the set-aside copy; if it fails, the copy is kept whole and named as in FR-005. Planted test (FR-009 u, ALB-073):
  a file added to the set-aside copy during the removal pause is still there, with its bytes, after the export.
- **FR-015**: The final removal of the set-aside old copy MUST go through one platform-seam call that removes nothing
  unless it can remove everything it was given. Windows: every entry is opened for deletion and marked before any is
  removed; when an open or a mark fails (a file open without share-delete, a deletion denied by an ACL, a read-only file),
  every mark is cleared and nothing is removed. macOS and Linux: before anything is removed, every file and the folder are
  checked for the immutable and append-only flags (macOS `UF_IMMUTABLE`, `SF_IMMUTABLE`, `UF_APPEND`, `SF_APPEND`; Linux the
  immutable and append-only attributes) and the folder for write access; any hit, an entry that is a folder or a link, or a
  check that cannot be made keeps the copy whole. When a removal still fails part way, it stops at once and reports the
  removed and the kept names (FR-005). Planted tests (FR-009), each set up while the export waits just before its final
  removal (a second test-only pause, `MG_TEST_ALBUM_EXPORT_REMOVE_GATE`, read only when set, written and waited for like
  FR-014's), except (s): (q) Windows, one old file held open by the test without share-delete (holding it before the run
  would stop the rename of T instead, ALB-055); (r2) Windows, one old file read-only; (r) Windows, deletion of one old file denied by an ACL (deny delete on the file and delete-child on the
  folder); (s) macOS, one old file locked with `chflags uchg` (Linux prints a skip: setting the immutable attribute needs
  root); each: exit 0, the album in place, `old_folder_kept` named, no `old_files_removed`, and every old file with its bytes
  under the kept name; (t) a top-level `.DS_Store` in an unchanged old export: replaced; in a refused one: kept with its bytes.
- **FR-012**: With `--overwrite`, `album export` MUST refuse a target T that is itself a link (a symbolic link or a
  junction), with `ws.cli.exists`, before any workspace is opened; it MUST never rename, remove or write through the link or
  the folder it points to. The refusal text is owner wording (contracts/album-export-target.md). The link check is made again
  right before T is renamed (same refusal, nothing changed), and the final removal never follows a set-aside folder that is
  itself a link or junction (FR-015 keeps it whole and named). (Outside reading of 12-28, finding 2.) The removal call cuts a
  trailing `/` (and `\` on Windows) from the folder path first, so `link/` is refused like `link` (Mac run at 723199c306;
  planted test ALB-084, `core.util_remove_folder_link` in tests/core/util/file_io_check.cpp). Planted tests (FR-009), each
  set up at a test-only pause and skipped with a printed reason where links cannot be made: (x) ALB-078, between the second
  check and the set-aside, T is swapped for a link (a junction on Windows) to a byte-identical copy: refused with the link
  sentence, the link and the copy unchanged, no run-owned folder left; (y) ALB-079, between the third check and the final
  removal, the set-aside folder is swapped for a link to a byte-identical copy: the album is exported, the link is kept and
  named, and the copy stays whole.
- **FR-017** (Mac run at 723199c306): A stopped export's only set-aside copy MUST be put back as T only when it holds every
  file its manifest.json lists, each unchanged (the FR-013 check passes as well). When any listed file is missing, or the
  copy has no readable manifest, it MUST NOT be put back: it stays under its set-aside name, untouched, and the command names
  it with how many of the listed files are missing, or that it has no readable manifest (owner wording,
  contracts/album-export-target.md); the export then goes on as for a missing target. The other users of the FR-013 check
  (the `--overwrite` check of T, its repeat before T is set aside, FR-016) keep their rule: a folder that lost some of its
  own files holds no person's work. Planted tests (FR-009): (v) ALB-082, 3 of the 8 listed files removed from the copy: not
  put back, named with "3 of the 8", its 6 files unchanged, a whole album written; (w) ALB-083, manifest.json removed: not
  put back, named, unchanged.

### Key Entities

- **Workspace folder (DIR)**: the song's folder with its store and history; never written, renamed or removed by an export.
- **Export target (T)**: the folder named by `--out`, normalized; replaced only by an album this run wrote, only with
  `--overwrite`; the one folder that existed before the run that the export may rename (to the set-aside name) and remove.
- **Run-owned folder**: a temporary or set-aside folder this run created under a fresh name; the only kind of folder the
  command may remove.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In all planted cases (parent of DIR, DIR, inside DIR, other case, link, a second path to the parent, a
  second path to a folder inside DIR, a candidate or song export file target that holds DIR), 0 files of the workspace change, appear
  or disappear, and the command reports the refusal.
- **SC-002**: In the planted overwrite with pre-existing `<target>.mgold` and `<target>.mgtmp0`, 100% of their files keep
  their bytes, and the target holds exactly the album files.
- **SC-003**: In the planted listen build, the pre-existing staging marker keeps its bytes, and the packet's file list and
  WAV hashes equal those of the same build without the marker.
- **SC-004**: The existing checks ALB-021..ALB-046 in `workspace.album_cli` and the listen tests pass unchanged.
- **SC-005**: In the planted failed final removals (T write-protected, a held file, an ACL denial, a locked file), the album
  is in place, the kept folder is named in the notice and the JSON, and 100% of the old files keep their bytes under that
  name; no run reports a copy as kept while any of its files is gone without naming them.
- **SC-006**: In the planted overwrite refusals of FR-013 and FR-014, 0 files in T change, appear or disappear, and the
  refusal names the first offending entries; the unchanged old album is replaced.

## Assumptions

- OD-4721-1 (reversible lead default, outside spec review 2026-12-25): the studio's own inside-project check compares case
  exactly (`studio_album_export.cpp:111`, `studio_core.cpp:387`). It guards file writes only and removes no folder, so it is
  out of scope here. Follow-up note: a later id should give those checks the FR-002 case rule (ignore case on Windows and
  wherever the drive does, refuse more when unsure) and test a differently cased project path on Windows. The owner may
  reverse this default and pull the change into MG-4721 without a new id.
- `studio reproduce` (unique folder per new revision id) and the studio dry-run scratch (random name, refuses an existing
  one) are left as they are.
- No change to the album bundle's files, `manifest.json` or their hashes.
- Windows is the platform of record; the tests also run on Linux and macOS, where the case-folding case states what it
  checked.
