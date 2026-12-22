# Contract: MG-2651 development checks (include/midigenesis/analysis/development_checks.h)

```
LabelCheck checkPlantedLabel(const Composition&, const std::vector<Note>& motif, const PlantedLabel&);
AlbumTrace traceAlbums(const std::vector<AlbumSong>&, const std::string& motifAlbum, const std::vector<Note>& motif);
DetectionError detectionError(const std::vector<AlbumSong>&, const std::vector<Note>& motif, int patterns, uint64_t seed);
Result<std::vector<InversionHit>> detectInversions(const Composition&, const std::vector<Note>& motif);
Result<Json> developmentChecksJson(const AlbumTrace&, const DetectionError&, const Claim&);
```
JSON `mg.development.checks/1`: {schema, claim{kind,fixture,evidence}, trace{...}, error{...}}. Errors:
development.checks.scope (empty fixture), development.checks.inversion_range, and the detector's own errors.
