# Data model: MG-1188

- **PathMapRow** (`docs/lab/history-words/engineering-path-map.tsv`, shared with MG-1186): `old_path`, `new_path`,
  `feature` = `MG-1188`; one row per moved file (130 at measurement, plus any file added to the folders before the
  move); each old path once; no new path twice; append-only.
- **FolderRename**: old prefix -> new prefix (research R1); every moved file's new path = new prefix + the rest of
  its old path.
