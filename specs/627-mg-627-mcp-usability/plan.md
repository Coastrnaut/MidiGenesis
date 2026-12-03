# Implementation Plan: MCP usability

**Branch**: `feat/mg-627-mcp-usability` | **Date**: 2026-12-03 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/627-mg-627-mcp-usability/spec.md`

## Summary

Additive output and input changes to existing built-in MCP tools plus one new read-only tool, all in the Qt-free
toolservice layer `mg_mcp` (research EP-19, MCP trial P4-P8, P10-P12):

| # | change | file | tool(s) |
|---|---|---|---|
| 1 | section activity map: `index`, `id`, `active_sections` per track; `active_tracks` per section | `src/mcp/inspection_tools.cpp` | `score.summary`, `score.sections` |
| 2 | named failing gene: `rejected_gene` per individual, region per genome entry, gene/track/region in `mcp.evolve.no_candidate` | `src/mcp/evolution_tools.cpp` | `evolve.search` |
| 3 | styles list `metrics.styles`; unknown-style refusal names it | `src/mcp/evaluation_tools.cpp` | new tool, `evaluate.metrics` |
| 4 | consistent track ids: `track_name` on diagnose slices (track = 0-based score.summary index) | `src/mcp/evaluation_tools.cpp` | `evaluate.diagnose` |
| 5 | per-track metric scope: `track`, `section`, `from_bar`/`to_bar`; `scope` in the result | `src/mcp/evaluation_tools.cpp` | `evaluate.metrics` |
| 6 | compact outputs (opt-in) | evaluation + evolution | `evaluate.metrics`, `evolve.search` |
| 7 | score labels: `score` + `metric_value` beside `value`; `a_score`/`b_score`/`a_value`/`b_value` beside `a`/`b` | evaluation + evolution | `evolve.rank`, `evolve.search`, `evaluate.compare` |
| 8 | roman numerals derived from the key in force; `roman_source` | `src/mcp/inspection_tools.cpp` | `score.harmony` |
| 9 | degenerate calibrated bands: `band_degenerate`, advisory fit fallback; review list | `src/mcp/evaluation_tools.cpp` | `evaluate.metrics`, `metrics.styles` |

Proof: a Qt-free CTest program `mcp_usability_core_check` drives the real `McpServer` (built-in registry, temp
workspace root holding a copy of a corpus song) with the fixed 8-call script of the spec's clarification, plus one
contract check per output change (positive and negative). Regenerated `docs/mcp/tool-catalog.md` and the interop
goldens come from the actual server output.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets

**Primary Dependencies**: mg_mcp (tool registry, workspace sessions), mg_core (analysis metrics/calibration/
localization, theory chord/scale helpers, mgl transactions). No new dependency.

**Storage**: none new; session candidates in memory as before; nothing written to disk.

**Testing**: Qt-free `mg_core_tests mcp_usability_core_check` (core and full presets, CTest
`core.mcp_usability_standalone`); existing QtTest `test_mcp_*` and `core.mcp_*` regressions; interop goldens
`mcp.stdio_legacy`/`mcp.stdio_modern`; catalog test.

**Target Platform**: Windows x64

**Project Type**: native library + stdio MCP server

**Performance Goals**: scoped metrics cost no more than whole-song metrics (copy + filter); compact metrics output
≤ 50% of the default for the full catalogue page (SC-003).

**Constraints**: core Qt/network-free; outputs stay under 256 KiB; deterministic; additive JSON only.

**Scale/Scope**: ~9 tool contract changes, 1 new tool, 1 new test program.

## Design details

### Interfaces (exact)

- `score.summary` track item: `+index:int>=0`, `+id:int>=0`, `+active_sections:string[]` (required).
- `score.sections` item: `+active_tracks:string[]` (required).
- `score.harmony` item: `roman` filled when derivable; `+roman_source:"score"|"derived"|"none"` (required).
  Derivation: key in force = last `keyChanges` entry with `bar <= chord bar (0-based)`, else `c.key`; scale via
  `theory::findScale`; quality from `theory::parseChordSymbol(symbol)` else pitch-class match against
  `theory::chordQualities()` (intervals < 12); degree via `theory::degreeOf(root, tonic, scale)`, else ±1 semitone with
  `b`/`#` prefix; upper case for major-family, lower case for `m*` (not `maj*`), `dim` → `o`; suffix kept
  (`m7` → `i7`, `maj7` → `Imaj7`, `m7b5` → `ii7b5` as plain text). Not derivable → `""` + `none`.
- `metrics.styles` (new, `catalog.read`, read only): input `{}`; output
  `{styles:[{name, calibrated:bool, calibrated_metrics:int, degenerate_bands:int, degenerate_metric_ids:string[], advisory_metrics:int}], schema_version, note}`.
  Names = union of `analysis::styleNames()` and calibration profile styles, sorted.
- `evaluate.metrics` input: `+track` (string 1..64), `+section` (string 1..64), `+from_bar`/`+to_bar` (1..100000),
  `+compact` (bool). Output: `+scope {track, track_index, section, from_bar, to_bar, notes, whole_song:bool}`
  (required), `+compact` (required), item `+band_degenerate` (with style + calibrated band); `explanation` and
  `direction` and the other descriptors (`family`, `kind`, `version`, `units`, `raw`; advisory range when a style is given) become optional (present unless compact; only `id`, `confidence`, `unknown` stay required). Errors: `mcp.evaluate.unknown_track`
  (`/track`), `mcp.evaluate.unknown_section` (`/section`), `mcp.evaluate.scope` (section with bars or from > to).
  Unknown style message: `... ; see metrics.styles for valid names`.
- `evaluate.diagnose` flagged item: `+track_name` (required, `""` for non-track slices).
- `evaluate.compare` objective item: `+a_score`, `+b_score`, `+a_value`, `+b_value` (optional numbers, present when
  known).
- `evolve.rank` `values[]` and `evolve.search` `objectives[]`: `+score`, `+metric_value` (present when known).
- `evolve.search` input `+compact`; individual `+rejected_gene:int` (when attributable); genome entry `+section` or
  `+from_bar`/`+to_bar`; output `+compact`, `+individuals_omitted`; no_candidate message:
  `no evaluation was accepted (<code> x<n> [gene <i> <track> <region>], ...); nothing was stored`.

### Scope semantics

Copy of the composition; for every track other than the scoped track the notes are cleared; scoped track notes
kept when `start` lies in `[t0, t1)` (section: `barToTick(startBar)`..`barToTick(startBar+bars)`; bars: as
`score.notes`). Metrics computed on the copy with `computeSymbolicMetrics`. Without `track`, a region keeps all
tracks' notes in the window. Structural validation runs on the unscoped score.

### Degenerate band rule

`td.sufficient && td.high - td.low <= 2 * analysis::kCalibrationBandMargin + 1e-9` → degenerate; fit from
`analysis::interpretMetric(v, style)` (advisory) with `fit_source:"advisory"`, `band_degenerate:true`, band numbers
kept. Non-degenerate: unchanged (`band_degenerate:false`).

### Gene attribution

Transaction diagnostics carry path `/ops/<i>`; the search builds 2 ops per gene → gene `i/2`. Rejections from the
MG-622 region guards carry the region label; mapped back to the gene whose region produced the first rejecting
finding when the guard report names it, else unattributed (field absent).

### Thread / transaction boundaries

All tools run in the server's single request thread as before; only `evolve.search` writes, through the existing
`WorkspaceSessions::createCandidate` transaction path (all-or-nothing store). No durable song workspace path is
touched by this feature (the "all edits through durable workspace" rule is unaffected: nothing new edits a score).

### Fixture / oracle

- Journey oracle: corpus song copy in a temp root; named metric's `fit` before ∈ {below, above} with
  `fit_source: calibrated`, after `within`; gate `passed` on the candidate; 8 calls, 0 errors; second run
  identical candidate revision. Song/metric chosen by measurement (research.md R-7).
- Contract oracles: hand-built compositions (known sections, silent track, key change, chords without numerals) with
  hand-computed expected maps/numerals.
- Goldens: `tests/fixtures/mcp/interop/*.expected.jsonl` regenerated from actual stdout; only the `tools/list` line
  may change. `docs/mcp/tool-catalog.md` from `--print-catalog`.

### Negative / security / accessibility

- Negative: unknown track/section, section+bars, reversed bars, unknown style message, unattributable rejection,
  chord with unknown quality → `none`, empty scope → unknowns not zeros.
- Security: no new capability; `metrics.styles` is `catalog.read`; no path/file argument; no network; nothing written.
- Accessibility: not a UI feature (no Qt change); outputs are text JSON, names/labels instead of colour or position.

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++20/MSVC/CMake only |
| II Local-first, offline, deterministic core | Pass: no network; `mg_core` unchanged; deterministic outputs |
| III Modular engines, safe optional integrations | Pass: additive MCP contract changes, capability model unchanged |
| IV Verified MIDI correctness | Pass: no MIDI writer change |
| V Test-first, evidence | Pass: red-phase log before implementation; contract test per change; logs in `.autonomy/evidence/MG-627/` |
| VI Honest quality claims | Pass: metric movement described as symbolic metric change, not quality; scripted agent labelled as such |
| VII Provenance, privacy, license | Pass: no copied music; corpus is the project's own fixture |
| Studio 2.0 durable composition | Pass: no new mutation path; search uses the existing candidate transaction path |

Post-design re-check: unchanged (Pass).

## Divergence note

Predecessor MG-626 (MCP authoring) is merged into main but not yet recorded in the ledger. This feature builds on it
(the `evolve.refine_keep` and documented transaction texts are in the goldens) and does not wait for its record.
Concurrent Round 5 features (MG-623 song metrics, MG-625 prompt kit, MG-630 album metrics) may edit `src/mcp`;
this feature keeps its edits inside the handlers and registrations of the tools listed above.

## Project Structure

```text
specs/627-mg-627-mcp-usability/   spec, plan, research, data-model, contracts/mcp-usability.md, quickstart, tasks, checklists
include/midigenesis/mcp/harmony_view.h  romanNumeralOf (new, MCP layer; public so the key-change case, unreachable through MGL, is contract-tested)
src/mcp/inspection_tools.cpp       summary/sections activity map, harmony roman numerals
src/mcp/evaluation_tools.cpp       metrics scope/compact/degenerate bands, metrics.styles, diagnose track_name, compare labels
src/mcp/evolution_tools.cpp        search gene attribution/regions/compact, rank/search objective labels
tests/core_standalone/mcp_usability_check.cpp   new Qt-free contract + journey check
tests/workspace_bridges.cmake      registration of core.mcp_usability_standalone (beside MG-626's check)
docs/mcp/tool-catalog.md, docs/mcp/protocol.md (short section)
tests/fixtures/mcp/interop/legacy_2025-11-25.expected.jsonl, modern_2026-07-28.expected.jsonl (regenerated)
```

## Complexity Tracking

None: no principle violation.
