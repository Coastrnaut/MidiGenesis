# Research: MG-4721 album export never deletes the workspace

All facts at main b75329331c.

## R1 - Which containment check

- **Decision**: add `mg::overlapsDir(a, b)` to `include/midigenesis/core/paths.h`: true when `isInsideDir(a, b, rule)` or
  `isInsideDir(b, a, rule)`. The rule is `CaseRule::Insensitive` on Windows (`platform::kCaseInsensitiveFileNames`) and
  otherwise `caseRuleAt` of the nearest existing folder of the target, except that any answer that cannot be read counts
  as Insensitive. `ws_cli.cpp`'s local `insideDir` (`:681-695`) is replaced by calls to it at `:754`, `:1402` and `:2003`;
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

## R2 - Fresh run-owned names

- **Decision**: the temporary album folder is `<target>.mgtmp-<16 hex>` created with `fs::create_directory`, which returns
  false (claim failed) when the name exists; up to 8 tries, then refuse `ws.cli.io` with nothing changed. The set-aside name
  for the old target is `<target>.mgold-<16 hex>`, checked not to exist immediately before `fs::rename(target, setAside)`.
  The random part comes from `std::random_device` as in the studio dry-run scratch (`src/cli_ws/studio_host.cpp:132-137`).
- **Rationale**: a rename cannot claim a name exclusively on every platform, but if a folder appeared under a 64-bit random
  name in between, the rename fails (Windows: a folder target is never replaced; POSIX: only an empty folder could be
  replaced, losing nothing). No fixed `.mgold` name means older leftovers are never touched.
- **Alternatives**: keep `.mgold` and refuse when it exists (rejected: blocks a person who has an old leftover, and the
  clarification says leave them alone); delete the old target first (rejected: not atomic).

## R3 - Failure order

- **Decision**: steps are (1) checks, (2) write the album into the run-owned temporary folder, (3) rename target ->
  set-aside, (4) rename temporary -> target, (5) remove set-aside. A failure at 2 or 3 removes only the temporary folder.
  A failure at 4 renames set-aside back to target, then removes only the temporary folder; if the rename back fails, nothing
  is removed and the message names both folders. A failure at 5 is a success with a notice naming the kept folder.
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
  used at `:460`) and new checks ALB-047..ALB-058 (see quickstart). The case variant runs on every platform and decides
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
  hash afterwards.
