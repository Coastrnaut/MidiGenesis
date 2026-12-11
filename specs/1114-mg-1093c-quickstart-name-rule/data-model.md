# Data Model: MG-1093c

No stored data. Two values (spec Key Entities):

- **Proposed folder name** (string, UTF-8, at most `kMaxFolderChars` code points): never a device name under the shared
  rule; repaired by inserting " song" before the first period.
- **Location check result** (`LocationCheck`: folder, path, problems, warnings): gains `composer.location.reserved` for
  the newly covered forms in the folder name or any non-drive parent component.
