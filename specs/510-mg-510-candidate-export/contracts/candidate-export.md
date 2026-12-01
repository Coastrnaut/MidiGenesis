# Contract: candidate export (MG-510)

Header `include/midigenesis/orchestration/candidate_export.h`, namespace `mg::orch`, mg_core (no Qt, no network).

| Function | Effect | Errors |
|---|---|---|
| `exportCandidate(service, request, at)` | writes new files only; workspace read only | cand.export.request, cand.export.folder, cand.export.exists, cand.export.io, ws.promote.hash, ws.service.revision, ws.version.*, ws.merge.unknown, audio.* |
| `exportFileNames(baseName, formats)` | pure | - |
| `suggestFreeExportName(directory, baseName, formats)` | reads the folder | - |
| `verifyExport(manifestPath)` | reads files | problems listed, never throws |

Guarantees: no existing file is modified; a refused export writes nothing; a failed export leaves only files that existed
before; the workspace is unchanged; the manifest's identities equal the exported version's.
