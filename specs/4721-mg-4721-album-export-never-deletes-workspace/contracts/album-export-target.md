# Contract: `midigenesis_ws album export DIR --out T [--overwrite]` target rules (MG-4721)

## Refusals (before anything is opened; nothing changed)

| Case | Code | Exit | Text |
|------|------|------|------|
| T is DIR or inside DIR | `ws.cli.inside_workspace` | as today | unchanged: "exports are copies and are never written inside the workspace directory; choose a folder outside it" |
| T holds DIR (DIR inside T), through links, case ignored per FR-002 | `ws.cli.inside_workspace` | same | **owner wording**: "the target folder holds the workspace; an export never replaces the folder of the song it exports, so choose a folder outside it. Nothing was changed" |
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
- Never removed or renamed: DIR, any folder that existed before the run other than T itself.
