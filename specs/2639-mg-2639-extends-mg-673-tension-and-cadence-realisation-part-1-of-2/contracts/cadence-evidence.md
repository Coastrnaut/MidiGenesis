# Contract: cadence evidence (MG-2639)

API (Qt-free, include/midigenesis/mgl/compiler.h): `CompileResult::cadenceEvidence`, `Json cadenceEvidenceJson(const
std::vector<CadenceEvidence>&)` giving an array of objects:
`{type, harmony, section, phrase, bar, start_tick, end_tick, key, approach: {text, symbol, root}|null, arrival: {text,
symbol, root}, targets: [pc...], realised, tracks: [{track, outcome, note: {pitch, tick, bar, length}|null}]}`.
include/midigenesis/mgl/directives.h: `const Note* cadenceDecidingNote(const std::vector<Note>&, const CadencePoint&,
TrackRole)` (null when no note starts in the cadence chord or the role is not pitched); `cadenceMet` unchanged in result.
No CLI or MCP output changes.
