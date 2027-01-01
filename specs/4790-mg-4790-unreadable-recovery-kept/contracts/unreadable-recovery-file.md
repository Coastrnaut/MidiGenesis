# Contract: an unreadable recovery file

On main since MG-4496 and MG-4877 (state of 2026-12-31):

- Damaged or too large: renamed beside itself to `recovery.unreadable-<UTC time>.mgj` (`-2`, `-3` when taken); no file is replaced. The status
  line gives the old path, the reason and the new path.
- Written by a newer version, or not to be renamed: it keeps its name and bytes, is named, and the window writes in another file.
- Can't be opened now (every `io.*` fault): it keeps its name and is looked at again at the next start.
- No window writes into, replaces or deletes such a file, also not at Save or at a normal close.
