# Contract: `midigenesis_ws album export DIR --out T [--overwrite]` target rules (MG-4721)

## Refusals (before anything is opened; nothing changed)

| Case | Code | Exit | Text |
|------|------|------|------|
| T is DIR or inside DIR | `ws.cli.inside_workspace` | as today | unchanged: "exports are copies and are never written inside the workspace directory; choose a folder outside it" |
| T is the root of a drive after normalizing | `ws.cli.usage` | as today for usage | **owner wording**: "the target must name a folder, not the root of a drive; nothing was changed" |
| T holds DIR (DIR inside T), through links, case ignored per FR-002, or T is the same folder as DIR or a folder above DIR by folder identity, or T or a folder above T is the same folder as DIR (another path: bind mount, UNC or admin share, mapped or `subst` drive) | `ws.cli.inside_workspace` | same | **owner wording**: "the target folder holds the workspace; an export never replaces the folder of the song it exports, so choose a folder outside it. Nothing was changed" |
| T is itself a link or junction (to a folder that neither holds nor lies inside DIR) and `--overwrite` is given (FR-012) | `ws.cli.exists` | as today for `ws.cli.exists` | **owner wording**: "the target is a link; an export never replaces a link or the folder it points to, so choose a real folder or a new name. Nothing was changed" |
| `--overwrite`, T exists and holds anything that is not a file listed in its `manifest.json` with a matching SHA-256 (FR-013) | `ws.cli.exists` | as today for `ws.cli.exists` | **owner wording**: "the target folder is not an unchanged album export: <up to three names> and <N> more are not files it wrote, or were changed since; an export replaces only an unchanged earlier export. Nothing was changed" (the "and <N> more" part only when there are more) |
| `--overwrite`, T exists and has no readable `manifest.json` of schema `mg.album.export/1` (FR-013) | `ws.cli.exists` | as today for `ws.cli.exists` | **owner wording**: "the target folder has no readable album manifest (manifest.json), so it is not an earlier export; an export replaces only an unchanged earlier export. Nothing was changed" |
| No fresh temporary name after 8 tries | `ws.cli.io` | as today | **owner wording**: "no free name for a temporary export folder next to the target; nothing was changed" |

`midigenesis_ws export` and `candidate export` use the same both-ways rule; their "holds" refusal uses the same code with
**owner wording**: "the target holds the workspace; choose a path outside it. Nothing was written".

## Replace steps (with --overwrite and an existing folder T)

0. T is absolute and normalized (no trailing separator); every name below is derived from it and sits beside it.
1. Write all album files into `<T>.mgtmp-<16 hex>` (claimed exclusively).
1a. If T exists now and `--overwrite` was not given: remove only the temporary folder and refuse with `ws.cli.exists`
   "the target folder already exists and was not changed; pass --overwrite to replace it" (FR-014). If T exists and
   `--overwrite` was given: run the FR-013 check again; a refusal removes only the temporary folder.
2. Rename T to `<T>.mgold-<16 hex>` (a fresh name checked absent just before; not claimed exclusively, FR-004).
3. Rename the temporary folder to T.
4. Check again, both ways, that `<T>.mgold-<16 hex>` is not DIR, a folder above DIR or a folder inside DIR (folder
   identity); then remove it through the platform seam, all or nothing (FR-015, research R11): Windows marks every file for
   deletion first and clears the marks on any failure; macOS and Linux check the immutable and append-only flags and the
   folder's write access first.

- Failure at 1 or 2: remove only the temporary folder; existing text "...; nothing was changed" (unchanged codes).
- Failure at 3: rename the set-aside folder back to T, remove only the temporary folder; text unchanged. If the rename back
  fails: nothing removed; **owner wording**: "cannot move the export into place, and the old folder could not be put back:
  it is now '<set-aside name>' and the new album is in '<temporary name>'; nothing was deleted".
- Failure at 4, or the check of step 4 fails: exit 0; stderr notice, **owner wording**: "warning: the album is exported; the
  old folder could not be removed and is kept as '<set-aside name>'". JSON adds `"old_folder_kept": "<name>"`. The named
  folder then holds the whole old copy.
- A removal at 4 that stops part way (only possible on macOS and Linux after the flags check passed): exit 0; stderr notice,
  **owner wording**: "warning: the album is exported; the old folder could not be removed whole and is kept as
  '<set-aside name>': <N> of its files were removed (<up to three names> and <M> more) and <K> are kept". JSON adds
  `"old_folder_kept"` and `"old_files_removed": [<every removed name>]` (FR-005).
- Before step 1, a stopped export's only set-aside copy with T missing (MG-4458 FR-002) is put back only when it holds every
  file its manifest.json lists, each unchanged (FR-017). Otherwise it stays where it is and the command goes on as for a
  missing T; stderr notice, **owner wording**: "note: the earlier album set aside as '<set-aside name>' is not put back: <N>
  of the <M> files its manifest.json lists are missing, so it is kept where it is", or, with no readable manifest, "note:
  the earlier album set aside as '<set-aside name>' is not put back: it has no readable manifest.json, so it is not known to
  be whole; it is kept where it is".
- The removal at 4 cuts a trailing `/` (and `\` on Windows) from the folder path first, so a link written as `link/` is
  refused like `link` (FR-012).
- Never removed or renamed: DIR, any folder that existed before the run other than T itself when it is an unchanged
  earlier export (FR-013), and never a link or the folder
  it points to (FR-012 refuses a link target first).

## Texts kept unchanged

"exports are copies and are never written inside the workspace directory; choose a folder outside it", "the target folder
already exists and was not changed; pass --overwrite to replace it", "the target exists and is not a folder; nothing was
changed", "the folder that should hold the export does not exist; create it first", "cannot replace the existing folder:
<reason>; nothing was changed", "cannot move the export into place; nothing was changed", and "...; nothing was exported".

## Planted tests (workspace.album_cli)

ALB-047..ALB-072, listed with their expected results in [quickstart.md](../quickstart.md); ALB-073..ALB-083 in the spec (FR-009, FR-012, FR-015..FR-017), and ALB-084 as `core.util_remove_folder_link` (FR-012).

## The FR-013 walk and .DS_Store (J4721d)

A regular file named `.DS_Store` at the top level of T is ignored by the FR-013 check (research R12); it is removed with the
old copy when T is replaced and kept when T is refused.
