# Contract: MIDI re-import as a candidate (MG-1452)

Header `midigenesis/orchestration/reimport_candidate.h`, namespace `mg::orch`, part of mg_core (no Qt, no network).

`Result<ReimportCandidate> reimportAsCandidate(ws::WorkspaceService& song, const std::string& path, std::optional<std::string> origin, const ws::Actor& person)`

1. Origin: `origin` (version id, branch or named version) when given, else member `revision` of
   `<directory>/<file stem>.manifest.json`. A manifest naming another workspace (member `workspace`) or not readable counts as none. Neither: `cand.reimport.origin`. Unresolvable: `cand.reimport.origin`.
2. The file is read with the MIDI reader (errors `ws.import.read`).
3. The origin holding a lock: `cand.reimport.locked`.
4. The file equal to the origin's own MIDI export (MG-1392 `sameMidiMusic`): `cand.reimport.unchanged`.
5. Branch `reimport/<stem>` or `reimport/<stem>-N` (smallest free N >= 2), kind draft, created at the origin version;
   the file's music committed on it as a manual edit by the person with `fileImport` (author "import"), reason
   `reimport midi <file name> against #<origin sequence>`, scope `importScope`.
6. Counts against the origin's own export read back: see data-model.md and the spec Clarifications.

Steps 1-4 store nothing. No other branch head moves. `ReimportCounts countReimportDiff(const Composition& origin, const Composition& file)` is pure.
