# Data Model: MG-4478

- **Old export manifest**: `album.export.manifest.json`, `files[]` of `{name, bytes, sha256}` (MG-1282), read once before
  the first write.
- **Planned names**: the album bundle's file names (`NN-<track>.mid`, `.mgl`, `manifest.json`).
- **Changed file**: a planned name present in DIR whose SHA-256 differs from `files[]`, is not listed, or is not a plain file.
- **replace_changed**: string, comma-separated file names, at most 4096 bytes; names that are not changed are ignored.
