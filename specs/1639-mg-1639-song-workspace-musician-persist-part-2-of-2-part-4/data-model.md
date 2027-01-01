# Data model: MG-1639

- `enum class ImportedAssetState { Present, Missing, Changed, Unreadable }`; names "present", "missing", "changed", "unreadable".
- `struct ImportedAsset { std::string name, licence, sha256; ImportedAssetState state; }`.
- `struct ImportedAssetList { bool listing = false; bool unreadable = false; std::string note; std::vector<ImportedAsset> assets; }`
  (`listing` false: the song folder has no `assets/LICENCES.json`; `unreadable`: the listing is not a JSON array of
  objects with string name, licence, sha256, or a name fails `validArchiveAssetName`).
- `Result<ImportedAssetList> listImportedAssets(const std::string& songFolder)`: reads only `songFolder/assets/`; never
  follows a link out of it (a link is reported `changed`); no network. Errors: `ws.import.io` only when the folder
  itself cannot be read.
