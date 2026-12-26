# Research: MG-4721 album export never deletes the workspace

All facts at main b75329331c. Updated after the re-check J4721b (MidiGenesis-tmp/research-r/J4721/report-b.md).

## R1 - Which containment check

- **Decision**: add `mg::overlapsDir(a, b)` to `include/midigenesis/core/paths.h`: true when `isInsideDir(a, b, rule)` or
  `isInsideDir(b, a, rule)`. The rule is `CaseRule::Insensitive` on Windows (`platform::kCaseInsensitiveFileNames`) and
  otherwise the three-way rule of R1b (Exact only when the drives of both paths answer "two folders"; no answer counts as
  one folder). `ws_cli.cpp`'s local `insideDir` (`:681-695`) is replaced by calls to it at `:754`, `:1402` and `:2003`;
  `sameOrInside` (`:1214-1217`, import) and the restore check (`:946`) keep their present one-way meaning by calling
  `isInsideDir` with the same rule.
- **Rationale**: `isInsideDir` (`paths.h:64-77`) already resolves links (weakly canonical) and refuses dangling-link tricks
  (MG-1093b); checking both directions covers "the target holds DIR". Ignoring case more often only refuses more.
- **Why import and restore stay one-way**: `import` and `restore` create a new workspace. They never replace, rename or
  remove a folder that existed before the run (import removes only what it created, `removeCreated` at `:1220-1227`;
  restore writes a new workspace through the library), so a destination that holds the source cannot lose it. Their one-way
  check refuses only what it refuses today; a both-ways check there would refuse inputs that work and protect nothing.
  Exports replace or write a target, so they use the both-ways rule.
- **Alternatives**: patch the local `insideDir` to compare the shorter prefix (rejected: duplicates the shared helper and
  keeps its missing dangling-link rule); `fs::equivalent` on each parent (rejected: only works for existing paths).

## R1b - Folder identity (J4721 B1, clarification 2026-12-25)

- **Decision**: add `mg::holdsByIdentity(t, dir)` to `paths.h`. It walks both ways (J4721b N1): true when `fs::equivalent(x,
  d)` holds for any pair where `x` is T or an existing folder above T and `d` is DIR, or where `x` is T and `d` is DIR or a
  folder above DIR. The first half catches T inside DIR through another name (`\\localhost\c$\...\DIR\store`), the second
  T holding DIR through another name. Folders that do not exist are skipped (the walk starts at the nearest existing
  folder of T); an unreadable answer for one pair is skipped, the comparison by path parts still applies. `album export`, `export` and
  `candidate export` refuse with `ws.cli.inside_workspace` when it holds, after the path-part check and before anything is
  opened. Just before the set-aside copy is removed, `album export` runs `holdsByIdentity(setAside, DIR)` again (both ways);
  if it holds, the copy is kept and named like a failed removal. For `export` and `candidate export` the file target's
  nearest existing folder is walked the same way, so a file written inside DIR through another name is refused too.
- **Rationale**: path parts cannot see a bind mount, a UNC or admin-share path, or a mapped or `subst` drive. A folder is only
  lost when T exists, and `fs::equivalent` compares the file system's own identity (volume and file id on Windows, device
  and inode on POSIX), so checking T and its parents against DIR, and T against DIR's parents, covers every existing target. The re-check covers a
  folder swapped in between the check and the removal.
- **Case rule (J4721 H3)**: `detail::caseAnswerAt` gives the three-way answer (1 one folder, 0 two folders, -1 no answer);
  `overlapCaseRule` compares case exactly only when both paths answer 0. The identity check makes it a second safeguard.

## R2 - Fresh run-owned names

- **Decision**: the temporary album folder is `<target>.mgtmp-<16 hex>` created with `fs::create_directory`, which returns
  false (claim failed) when the name exists; up to 8 tries, then refuse `ws.cli.io` with nothing changed. The set-aside name
  for the old target is `<target>.mgold-<16 hex>`, checked not to exist immediately before `fs::rename(target, setAside)`.
  It is fresh, not claimed exclusively (J4721 M5): the remaining risk is stated in FR-004. Both names are derived from the
  normalized target (R7).
  The random part comes from `std::random_device` as in the studio dry-run scratch (`src/cli_ws/studio_host.cpp:132-137`).
- **Rationale**: a rename cannot claim a name exclusively on every platform, but if a folder appeared under a 64-bit random
  name in between, the rename fails (Windows: a folder target is never replaced; POSIX: only an empty folder could be
  replaced, losing nothing). No fixed `.mgold` name means older leftovers are never touched.
- **Alternatives**: keep `.mgold` and refuse when it exists (rejected: blocks a person who has an old leftover, and the
  clarification says leave them alone); delete the old target first (rejected: not atomic).

## R7 - Normalized target (J4721 M6)

- **Decision**: the album export makes T absolute and lexically normal and removes a trailing separator before any check;
  the temporary and set-aside names come from that form. A T whose file name is empty after this (the root of a drive) is
  refused with `ws.cli.usage` and the owner-wording text of the contract.
- **Rationale**: with `--out out/` the file name is empty and the sibling names would land inside T (ws_cli.cpp:2257).

## R3 - Failure order

- **Decision**: steps are (1) checks, (2) write the album into the run-owned temporary folder, (3) rename target ->
  set-aside, (4) rename temporary -> target, (5) remove set-aside. A failure at 2 or 3 removes only the temporary folder.
  A failure at 4 renames set-aside back to target, then removes only the temporary folder; if the rename back fails, nothing
  is removed and the message names both folders. A failure at 5 is a success with a notice naming the folder that holds what is left of the old copy (J4721 B2: a
  failed `remove_all` may already have removed part of it). Before step 5 the identity re-check (R1b) runs, and the copy is
  removed only when every folder and file in it may be changed by its owner; otherwise it is kept whole and named.
- **Rationale**: the person's old export is never lost before the new one is in place.

## R4 - studio listen staging

- **Decision**: staging is `<key-dir>/staging-<16 hex>` claimed with `fs::create_directory` after `create_directories(key-dir)`;
  removed at the end (`:669`) and on every refusal after it was made. A pre-existing `staging` (or any other) folder is not
  read, written or removed. The key, packet, manifest and hashes do not name the staging folder (the WAV bytes are copied
  into the packet from memory, `:621-640`), so their bytes are unchanged.
- **Alternatives**: refuse a key folder that holds `staging` (rejected: a refusal the person did not need).

## R5 - Studio inside-project checks (not changed)

- `studio_album_export.cpp:111` and `studio_core.cpp:387` call `isInsideDir` with `CaseRule::Exact`. On Windows a
  differently cased project path passes. These guard file writes only (no folder removal), so this feature leaves them;
  OD-4721-1 is recorded as a reversible lead default (outside spec review 2026-12-25): out of scope, with the follow-up
  note in spec.md Assumptions (give those checks the R1 case rule under a later id).

## R5b - A target that is itself a link (FR-012)

- **Decision**: with `--overwrite`, refuse a target that is a symbolic link or a junction (`fs::symlink_status` is a link,
  or on Windows a junction reparse point), `ws.cli.exists`, before anything is opened.
- **Rationale**: renaming and removing a link behaves differently across platforms and library versions (a junction may be
  walked by a recursive removal). Refusing is the only rule that loses nothing everywhere; the person names a real folder.
- **Alternatives**: replace only the link (rejected: needs a per-platform proof that the removal never walks into the
  pointed-to folder).

## R6 - Tests

- `album_cli_check.cpp` gains a helper that lists every file under a folder with its SHA-256 (`mgh::sha256File`, already
  used at `:460`) and new checks ALB-047..ALB-062 (see quickstart). The case variant runs on every platform and decides
  its expectation from the drive, not from the platform name: it asks whether the differently cased path names the same
  folder (`fs::exists` of the other spelling and `fs::equivalent` with DIR or its parent). When it does (Windows, default
  macOS), the test requires the refusal `ws.cli.inside_workspace`; when it does not (a case-sensitive drive), it requires
  that the export, refused or not, left every file under DIR unchanged and wrote nothing inside DIR, removes any new
  differently cased folder it made, and prints "case rule checked: sensitive". The test therefore cannot pass without
  checking one of the two outcomes.
- ALB-056 (candidate export, FR-006): the containment check runs before the store is opened, so the test needs no kept
  candidate; it passes any id. On the unfixed code the target passes the check and the command fails later with another
  code, so the test fails before the fix.
- ALB-057 (failed final removal, FR-005): on Linux and macOS the test plants a sub-folder with its write permission removed
  inside the old target. Renaming the old target still works (it needs write permission on the parent only), but removing
  the set-aside copy fails, so step 5 fails after the new album is in place. The test restores the permission and cleans up
  afterwards. It prints a skip reason on Windows (no reliable way to let the rename succeed and the removal fail without a
  product test hook) and when run as root (permissions are not enforced); Linux and macOS CI run it.
- `listen_cli.cmake` PART=packet plants `${K}/staging/marker.txt` before the first successful packet build and compares its
  hash afterwards. It also plants `staging/<first item name>` (a file with the name of a rendered item) and requires its
  bytes unchanged, and plants `staging/marker.txt` in the key folder of the failed-render case (`listen.render_failed`)
  and requires it unchanged and no `staging-*` folder left. That failed-render row is a guard for the new cleanup, not a
  plant: the old code also left a pre-existing `staging` folder alone on a failed render (J4721b plant 3).
- J4721 plant fixes: ALB-048 requires `ws.cli.inside_workspace`; ALB-052 compares the whole entry list of the target's
  parent before and after (the old code's `.mgtmp0`/`.mgold` names would show); ALB-057 puts every old file under the
  protected sub-folder and requires those files in the kept folder; every planted folder sits under `work/mg4721` (ALB-030
  checks the top of `work`). New: ALB-059 a second path to the parent, ALB-060 `--out <out>/ --overwrite`.
- J4721b plant fixes: ALB-059 runs through `\\localhost\<drive>$\...` on Windows (MSVC's weakly canonical form resolves a
  `subst` drive to its real path, so a `subst` row passes without the identity check; it stays as an extra row) and prints
  which form ran. When the second path opens but `fs::equivalent` gives no answer, the case fails (never skipped); when
  the admin share cannot be opened at all (no admin share on the machine), it prints a skip. Linux bind mount as root only;
  Linux and macOS CI therefore prove the identity check by unit rows only. ALB-061: the same second path to an existing
  folder inside the workspace copy (N1), `--overwrite`, refused `ws.cli.inside_workspace`, every file unchanged. ALB-062:
  `--out X:\\ --overwrite` where `X:` is a free drive letter mapped with `subst` to a scratch folder under the test's work
  folder: refused `ws.cli.usage`, scratch folder unchanged; the mapping is removed afterwards; printed skip when no drive
  letter is free or not on Windows.
- Coverage only (J4721b "Plants that would pass with the fix deleted"): the re-check before the removal (no planted case can
  swap a folder in between; it is covered by a unit row on `holdsByIdentity`), the listen failed-render row (a guard), the
  `core.util_paths` rows that compare DIR with itself and its parents through the same spelling (a path-part check passes
  them too; the identity proof is ALB-059/061 and the new two-way unit rows), and `looksRemovable` (ALB-057 passes without
  it, since the protected files survive `remove_all` anyway; the pre-check is best effort, N3).

## R8 - Only an unchanged earlier export is replaced (lead decision after Music's review, FR-013)

- **Decision**: with `--overwrite` and an existing T, read `T/manifest.json` (at most 64 MiB, `Json::parse`); it must be an
  object with `schema` `mg.album.export/1` and a `tracks` array whose items give `mgl`/`mgl_sha256` and `mid`/`mid_sha256`.
  Walk T (`recursive_directory_iterator`, links not followed): every entry other than `manifest.json` at the top must be a
  regular file at the top whose name is listed, with a SHA-256 (`sha256File`) equal to the listed one. Anything else (a
  folder, a link, an unlisted or edited file) is an offender. Offenders are sorted, the first three are named and the rest
  counted. A missing, unreadable or foreign manifest is its own refusal. Both refuse with `ws.cli.exists` before anything is
  created, renamed or removed. The check runs again just before step 2 (T set aside), after the temporary folder is written;
  a refusal there removes only the temporary folder.
- **Rationale**: the old rule let `--overwrite` remove any folder the person named, including files the export never wrote
  (a mix, notes, a `.git` file). The manifest is the export's own record of what it wrote, so a folder that matches it
  exactly holds nothing of the person's. A listed file that is missing loses nothing, so it is not refused.
- **Own folders**: the temporary `<T>.mgtmp-<hex>` and set-aside `<T>.mgold-<hex>` folders sit beside T, never inside it, so
  they never appear in the walk.
- **Alternatives**: move only the listed files (rejected: leaves a mixed folder and still needs the same check); refuse every
  existing T (rejected: breaks the overwrite the person asked for).

## R9 - The replace step checks --overwrite again (FR-014)

- **Decision**: at the replace step, `if (exists(T) && !--overwrite)` refuses with `ws.cli.exists` and the existing text, after
  removing only the temporary folder. The test pause: when the environment variable `MG_TEST_ALBUM_EXPORT_GATE` names a file,
  the export writes `<file>.waiting` after its checks and before the replace step, then waits up to 30 s for `<file>` to exist.
  The test (ALB-068) starts the export with that variable, waits for `<file>.waiting`, creates T with a marker, creates
  `<file>`, and requires `ws.cli.exists` with T unchanged. Unset (every real run), nothing is read or written.
- **Rationale**: the existence check before the album is written leaves a window; without the flag a folder made in that
  window (a second export to the same new name) was set aside and removed.
- **Alternatives**: claim T itself with `create_directory` and write into it (rejected: a partial album would be visible);
  race the export from the test without a pause (rejected: not reproducible).

## R10 - ALB-057 now write-protects T (FR-009 e)

- **Decision**: since T may hold only exported files, ALB-057 removes owner-write from T itself. A rename within the same
  parent needs write permission on the parent only, so step 2 and 3 succeed; the best-effort pre-check sees T unwritable and
  keeps the copy whole, so every old file keeps its bytes under the named folder. Linux and macOS only (T029).

## R11 - Removing the set-aside copy all or nothing (FR-015, J4721d)

- Decision: one platform-seam call, `mg::platform::removeFolderWhole(folder)`, replaces the owner-write pre-check
  (`looksRemovable`) and `remove_all`. It removes only a folder whose entries are all regular files (FR-013 guarantees that
  for an unchanged export; anything else keeps the folder whole) and returns which names were removed and which are kept.
  - Windows: each file is opened with `DELETE` access (`FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE`,
    `FILE_FLAG_OPEN_REPARSE_POINT`), then marked with `SetFileInformationByHandle(FileDispositionInfo, DeleteFile = TRUE)`.
    The open fails for a file another program holds without share-delete (sharing violation) and for a deletion an ACL
    denies; the mark fails for a read-only file. On any failure every mark already set is cleared (`DeleteFile = FALSE`)
    and every handle closed: nothing is removed. When all are marked, closing the handles removes them, then
    `RemoveDirectoryW` removes the folder. A file another program had open with share-delete stays until that program
    closes it; the folder is then kept and the call reports exactly which names are still present.
  - macOS: `lstat` of every file and of the folder; any of `UF_IMMUTABLE`, `SF_IMMUTABLE`, `UF_APPEND`, `SF_APPEND` in
    `st_flags` keeps the folder whole. Linux: `ioctl(FS_IOC_GETFLAGS)` on each file and the folder (opened `O_RDONLY |
    O_NOFOLLOW | O_NONBLOCK`); `FS_IMMUTABLE_FL` or `FS_APPEND_FL` keeps it whole; a file system without the call (`ENOTTY`,
    `EOPNOTSUPP`) counts as "no flags". Both: `access(folder, W_OK | X_OK)` must hold. Then the files are unlinked in name
    order; at the first failure the call stops and reports the removed and the kept names; then `rmdir`.
- Rationale: on Windows the marks make the removal all or nothing without a race between a check and the removal. POSIX
  has no such transaction, so the flags are checked first and a later failure is named exactly, never reported as a whole
  copy kept.
- Alternatives: moving files one by one into a second folder and back (more renames that can fail); checking only and then
  `remove_all` (the Mac's 8-of-9 case: a check that misses a reason removes part); asking the person (the export is done).
- Tests: ALB-069 (Windows, a file held open by the test without share-delete), ALB-070 (Windows, `icacls` deny delete on
  one file and delete-child on the folder), ALB-071 (macOS `chflags uchg`; Linux prints a skip because `chattr +i` needs
  root), ALB-072 (`.DS_Store`). A failure part way after a passing check cannot be planted without a product hook; it is
  covered by review (the stop-and-name path).

## R12 - .DS_Store (FR-013, J4721d)

- Decision: the FR-013 walk is MG-4915's shared `mg::notAsWritten(T, listed files and hashes, {"manifest.json"}, false)`
  (written_folder.h/.cpp taken unchanged from e73f3d183e, so both branches hold the same bytes); with `false` a
  `.DS_Store`, `Thumbs.db` or `desktop.ini` file is skipped. A regular file named `.DS_Store` at the top level of T is skipped by the FR-013 walk. Elsewhere it counts like
  any other entry. A refused T is never touched. Rationale: the Finder writes it when the folder is shown; it holds no music.
