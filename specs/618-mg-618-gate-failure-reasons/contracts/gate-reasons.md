# Contract: gate failure reasons

## Core
```cpp
namespace mg::theory {
enum class RangeSource { Program, RoleDefault };
struct ResolvedInstrument { const InstrumentProfile* profile; RangeSource source; };
ResolvedInstrument instrumentForTrack(TrackRole role, int program);
}
namespace mg::analysis {
struct DeclaredRegister { int low = 0; int high = 127; std::string text; };
// GateConfig: + declaredRegisters (by track name), + maxRangeReasonsPerTrack = 32
Json gateReasonsJson(const Composition& c, const GateResult& g);  // error diagnostics only
}
```

## Range reason message (per note)
`track BASS: note D1 (26) at bar 1 is below synth_bass range E1..G4 (28..67, from PROGRAM 38); REGISTER D1..D3`
Source wording: `from PROGRAM n` or `role default for bass; PROGRAM n is not a catalogued bass instrument`.

## CLI
- `analyze FILE`: on failure adds `"hardGateReasons": [...]`; unchanged on pass; exit code unchanged.
- `mgl compile PLAN --out F`: after the `wrote ...` line, on failure prints `gate: fail (N reasons)` then
  `  [code] message` per reason; exit code 0 when compilation succeeded.

## Export
`quality_report.json`: on failure adds `hardGateReasons`; unchanged on pass.

## MCP `evaluate.gate`
Each diagnostic: existing `severity, code, message, track_id, note_id, tick` plus required `track` (string) and
`track_index` (integer, -1 when no track). Output schema updated accordingly.
