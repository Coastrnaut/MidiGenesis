# MG-3598 · Read-only chart analysis

**Feature**: MG-3598 (design v2 F6) | **Landed**: 4a5320d25 | **Status**: never gated, so this text may still change

A musician can inspect a supplied industrial or funk chart before deciding whether to edit it. Studio and MCP expose the
same Qt-free observation object. No provider, generation, grading, project write or implicit reference library.

## Terms

- **Chart**: an MG Chart text file in the industrial or the funk dialect (MG-3570..3574).
- **Lead lane**: a lane that carries a melody. Industrial: `GTS`, `LEAD`, `LEAD2`. Funk: `GTS`, `SOLO`, `LEAD`. Any
  track with the role Lead also counts.
- **Top line**: for one lead lane, the highest note at each start time. Chords in that lane become one note per start.
- **Step**: a move of one or two semitones between two neighbouring notes of a top line. A repeated note is not a move
  and is left out of the count.
- **Stepwise share**: steps divided by moves in a top line; `unknown` when the line has no moves.
- **Possible broken chord** (`possible_arpeggio_only`): a top line with at least four notes, no steps, whose distinct
  pitch classes are exactly the notes of one major or minor triad. It is a hint, never a verdict.
- **Weight profile**: a named set of metric weights (for example `rock` or `funk`), chosen by the person. There is no
  default.
- **Composite (`C_W`)**: the weighted average of the measured metrics under the chosen weight profile.
  **Coverage** is the share of the profile's weight that has a measured value. **Excluded** lists the metrics left out
  because they have no evidence in this chart.
- **Unknown**: the value printed when the chart has no evidence for a field (no pitched notes for a key, no moves for
  a stepwise share, no energy or dynamics data, no references). It is never replaced by a guess.
- **Loop drift**: a used pattern whose bar count neither divides nor is divided by the declared harmony loop length
  (`--loop-bars`). Without a declared loop it is `unknown`. It is a hint, never a verdict.
- **Fingerprint**: the existing six-interval onset-contour fingerprint (MG-085 `fingerprint`): the sequence of pitch
  intervals between six neighbouring notes of a top line, collected over the whole line.
- **Reference overlap**: the share of this chart's fingerprints also found in a reference chart (MG-085
  `screenOriginality`), from 0 to 1. A chart compared with itself gives 1.
- **Approved reference**: a chart the person supplies with provenance `original` or `approved:<reason>`.

## User scenarios

### Story 1: inspect a chart from the studio (priority P1)

1. **Given** a readable industrial chart file, **when** the person runs
   `studio chart analyze FILE --dialect industrial --weights rock --json`, **then** the command exits 0 and prints one
   `mg.chart.analysis/1` object naming the weight profile, the composite with its coverage and exclusions, three lead
   rows, the sections, the used patterns and the metrics, with `unknown` where evidence is absent.
2. **Given** the same file and `--loop-bars 4`, **when** the command runs, **then** every used pattern carries a
   `loop_drift` value that follows the loop-drift rule.
3. **Given** no `--dialect` or no `--weights`, **when** the command runs, **then** it exits 2 with
   `studio.usage.chart`. **Given** a file that does not exist, **then** it exits 3 with `studio.io.chart`.

### Story 2: compare with chosen references (P2)

1. **Given** a references file holding the chart itself with provenance `approved:<reason>`, **when** the person adds
   `--references FILE`, **then** the reference overlap is 1.0 and the result equals the core result with that list.
2. **Given** a reference with any other provenance, a duplicate id or more than eight references, **then** the call is
   refused with `chart.analysis.reference` or `chart.analysis.references`. **Given** a references file that is not a
   JSON array, **then** the command exits 2 with `studio.usage.chart`.

### Story 3: the same object through MCP (P2)

1. **Given** the chart text inline, **when** an assistant calls the read-only MCP tool `chart.analyze` with the same
   dialect, weights and loop, **then** it returns the same bytes as the core function and the studio command.

### Edge cases

- An empty chart or one with no sounding notes is refused (`chart.analysis.empty`); one the reader cannot read is
  refused (`chart.analysis.read`); one over 262144 bytes, 50000 notes or 512 sections is refused
  (`chart.analysis.limit`).
- A percussion-only chart gives `unknown` for the key and for every pitch metric.
- A chart with one instrument gives `unknown` for the metrics that need two parts.
- Recoverable reader findings do not refuse; they are counted in `diagnostics`.

## Requirements

### Contract

1. Expand into a temporary score with the existing timing and trim rules. Refuse an empty or unusable score and missing
   or unknown weights. Report recoverable reader findings as a count. Keep raw source and live score untouched.
2. Name the explicit weight profile and composite including coverage and exclusions. Estimate harmony from pitched notes
   only. No inferred chord map. Report section counts and measured metrics. Use "unknown" when evidence is absent.
3. Report each lead independently, including silent leads. Use the top note per onset within one lane. A step moves one
   or two semitones. Exclude repetitions from the denominator. A single triad explaining all distinct pitch classes with
   at least four onsets and no steps is a possible broken chord, never a verdict. Compare used pattern bar counts only
   to an explicitly supplied harmony loop. Phase drift and melody observations are hypotheses.
4. Optional likeness uses only explicitly chosen approved references. Compare onset contours with the existing
   six-interval fingerprint. No reference or insufficient data means unknown. Never expose source excerpts or make an
   originality claim.
5. Expose `studio chart analyze FILE --dialect industrial|funk --weights PROFILE [--loop-bars N] [--references FILE]`
   and read-only `chart.analyze` with inline references. No role change. References are an array of
   {id,dialect,source,provenance}, at most eight, with original or approved: provenance. No file access through MCP.

### Functional requirements

- **FR-001** (Contract 1): the analysis works on a temporary score built from the chart text; it writes no file, project
  or workspace, and the chart file keeps its bytes.
- **FR-002** (1): refusals use the `chart.analysis.*` codes: `limit`, `read`, `empty`, `weights`, `loop`,
  `references`, `reference`; an unknown profile name gives `score.unknown_profile`, and a chart the expansion stops on
  keeps the expansion's own `chart.expand.*` code. The F1 check codes are neither reused nor redefined.
- **FR-003** (1): recoverable reader findings are reported as the integer `diagnostics`, not as a refusal.
- **FR-004** (2): the composite names its profile, basis, coverage and excluded metrics; its value is `unknown` when
  coverage is 0.
- **FR-005** (2): the key is estimated from pitched notes only and only with three or more pitch classes; otherwise
  `unknown`. No chord map is inferred, so chord-dependent metrics are `unknown`.
- **FR-006** (2): metrics without evidence in the chart are `unknown` and are excluded from the composite.
- **FR-007** (3): one row per lead lane of the dialect, silent leads included, with onsets, moves, stepwise share and
  the possible-broken-chord hint as defined in Terms.
- **FR-008** (3): one row per section (first bar, bars, onsets, notes per bar) and one row per used pattern with its
  bar count and loop drift.
- **FR-009** (4): likeness is `unknown` without references; with approved references it reports one overlap per
  reference and the maximum; no source text is returned.
- **FR-010** (5): the studio command and the MCP tool return the core object byte for byte; the MCP tool is read-only
  and takes chart text, never a path.
- **FR-011** (all): the same input gives the same bytes on a repeat call.

### Success criteria

- **SC-001**: the core, studio and MCP objects are byte-equal on both fixtures (`mgl.chart_analysis`,
  `cli.studio.chart_analyze`).
- **SC-002**: every refusal named in FR-002 that the tests plant is refused with its code, and the chart file is
  unchanged afterwards.
- **SC-003**: over the 400 supplied charts (200 industrial, 200 funk), every present chart gives an object or a named
  refusal, missing inputs are counted apart, a repeat call gives the same bytes for 100% of analysed charts, and self
  comparison gives overlap 1.0 wherever overlap is measurable. This is a development run (not a registered test), with
  a README and SHA256SUMS; the registered test `mgl.chart_analysis_planted_corpus` runs the same routine on a planted
  manifest.
- **SC-004**: one analysis of a supplied chart takes under 1 second on the development machine.

## Dependencies and assumptions

- The MG Chart reader `readChart`, the expansion `expandChart` and the score conversion `toComposition`
  (MG-3570..3574), with their timing and trim rules.
- The metric engine `computeMetrics`, the key estimate `estimateKey` (notes only), the composite `compositeScore`
  with `weightProfileFor` (MG-086, MG-634) and the section cut `sectionCut` (section trajectory).
- The fingerprint and screen `fingerprint` / `screenOriginality` with `ReferenceCorpus` (MG-085).
- The studio's guarded file read (holdout refusal, size limits) and the MCP tool registry (`SideEffect::ReadOnly`).
- The 400-chart corpus is the F5/F8 corpus listed in C:/GIT/MidiGenesis-tmp/parity/proof-A-results-v2
  (`industrial.tsv`, `funk.tsv`); it stays outside the repository.

## Verification

Each item names the expected outcome.

| Check | Expected outcome | Where |
|---|---|---|
| Empty input | refused, `chart.analysis.empty` | `mgl.chart_analysis`, planted corpus |
| Percussion-only input | object; key, stepwise ratio and scale alignment `unknown` | `mgl.chart_analysis` |
| Unavailable metrics | energy arc and dynamic arc `unknown`; one-instrument chart gives `unknown` role separation and dissonance | `mgl.chart_analysis` |
| Multiple leads | three lead rows; the third is `LEAD2` (industrial) or `LEAD` (funk) | `mgl.chart_analysis` |
| Triads versus non-triads | 60-64-67-60 flagged; 60-65-70-60 not flagged; too few notes `unknown` | `mgl.chart_analysis` |
| Aligned and drifting patterns | every used pattern's `loop_drift` equals the loop-drift rule for `loop_bars` 3 | `mgl.chart_analysis` |
| Missing or unknown weights, bad loop | refused | `mgl.chart_analysis` |
| Malformed references | unapproved provenance refused; a non-array file exits 2 | `mgl.chart_analysis`, `cli.studio.chart_analyze` |
| Self comparison | overlap 1.0 | `mgl.chart_analysis`, `cli.studio.chart_analyze`, corpus run |
| MCP and studio equivalence | byte-equal to the core object | `mgl.chart_analysis`, `cli.studio.chart_analyze` |
| Protected state | the chart file keeps its bytes; the MCP tool is read-only | `cli.studio.chart_analyze`, `mgl.chart_analysis` |
| All 400 supplied charts by dialect | per dialect: songs, missing inputs, analysed, refused by code, repeat-equal, self overlap 1.0 | development run C:/GIT/MidiGenesis-tmp/f6-corpus (README.txt, SHA256SUMS); `mgl.chart_analysis_planted_corpus` |

No listening or quality inference.
