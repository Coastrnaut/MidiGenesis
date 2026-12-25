# Contract: `midigenesis_ws album export DIR --out T [--overwrite]` target rules (MG-4721)

## Refusals (before anything is opened; nothing changed)

| Case | Code | Exit | Text |
|------|------|------|------|
| T is DIR or inside DIR | `ws.cli.inside_workspace` | as today | unchanged: "exports are copies and are never written inside the workspace directory; choose a folder outside it" |
| T holds DIR (DIR inside T), through links, case ignored per FR-002 | `ws.cli.inside_workspace` | same | **owner wording**: "the target folder holds the workspace; an export never replaces the folder of the song it exports, so choose a folder outside it. Nothing was changed" |
| T is itself a link or junction (to a folder that neither holds nor lies inside DIR) and `--overwrite` is given (FR-012) | `ws.cli.exists` | as today for `ws.cli.exists` | **owner wording**: "the target is a link; an export never replaces a link or the folder it points to, so choose a real folder or a new name. Nothing was changed" |
| No fresh temporary name after 8 tries | `ws.cli.io` | as today | **owner wording**: "no free name for a temporary export folder next to the target; nothing was changed" |

`midigenesis_ws export` and `candidate export` use the same both-ways rule; their "holds" refusal uses the same code with
**owner wording**: "the target holds the workspace; choose a path outside it. Nothing was written".

## Replace steps (with --overwrite and an existing folder T)

1. Write all album files into `<T>.mgtmp-<16 hex>` (claimed exclusively).
2. Rename T to `<T>.mgold-<16 hex>` (a name that did not exist).
3. Rename the temporary folder to T.
4. Remove `<T>.mgold-<16 hex>`.

- Failure at 1 or 2: remove only the temporary folder; existing text "...; nothing was changed" (unchanged codes).
- Failure at 3: rename the set-aside folder back to T, remove only the temporary folder; text unchanged. If the rename back
  fails: nothing removed; **owner wording**: "cannot move the export into place, and the old folder could not be put back:
  it is now '<set-aside name>' and the new album is in '<temporary name>'; nothing was deleted".
- Failure at 4: exit 0; stderr notice, **owner wording**: "warning: the album is exported; the old folder could not be
  removed and is kept as '<set-aside name>'". JSON adds `"old_folder_kept": "<name>"`.
- Never removed or renamed: DIR, any folder that existed before the run other than T itself, and never a link or the folder
  it points to (FR-012 refuses a link target first).

## Texts kept unchanged

"exports are copies and are never written inside the workspace directory; choose a folder outside it", "the target folder
already exists and was not changed; pass --overwrite to replace it", "the target exists and is not a folder; nothing was
changed", "the folder that should hold the export does not exist; create it first", "cannot replace the existing folder:
<reason>; nothing was changed", "cannot move the export into place; nothing was changed", and "...; nothing was exported".

## Planted tests (workspace.album_cli)

ALB-047..ALB-058, listed with their expected results in [quickstart.md](../quickstart.md).
