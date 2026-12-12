# Data model: MG-1165

- **RenameRow** (`tests/test-rename-map.tsv`): `kind<TAB>old<TAB>new<TAB>feature`; kind in {`test`, `label`}; new is a
  name or `retired`; feature is `MG-1165` for renames or the retiring id (MG-1087) for retirements; rows sorted by old;
  old unique; new unique among non-retired rows.
- **NameBaseline** (feature evidence): sorted registered names and labels before and after, with counts.
- **ProtectedSet** (feature evidence): path and sha256 of frozen records, the 23 registration paths, gated spec folders
  and paper pin files, before and after.
- **ManifestResolution** (feature evidence): manifest path, cited name, resolved name or retirement, `unresolved` count.
