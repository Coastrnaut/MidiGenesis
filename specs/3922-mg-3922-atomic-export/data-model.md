# Data model: MG-3922

- **Fault point**: SaveStep Create | Write | Flush | Replace (old file expected) | FolderFlush (new file expected).
- **Folder state** after an export: the set of file names and the bytes of the target.
- **Reference**: the target's bytes from an export of the same version to an empty folder.
No stored format changes.
