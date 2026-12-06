# Implementation Plan: Adherence instrument in the studio CLI and MCP

**Branch**: `feat/mg-668-adherence-instrument` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/668-mg-668-adherence-instrument-in-the-studio-cli-and-mcp/spec.md`
(MG-668, R6-007; prompts docs/lab/round6/prompts.md#r6-007).

## Summary

One per-field adherence report, built once in mg_core over the existing public checks, served by two thin product
routes: the studio command `studio adherence` (both studio hosts, `mg.studio.cli/1`) and the existing read-only MCP
tool `evaluate.adherence` (new optional `plan` input, new `instrument` output object). The report compares plan vs brief
(tempo, metre, key, length, sections) and score vs plan (tempo, metre, key, length, sections, chords), each with
`pass` and a signed `margin`; the score's key is judged only by `estimateKey(c, KeyEvidence::NotesOnly)`, the shipped
`KeyEvidence::NotesAndFinalChord` estimate is printed beside it as `shipped` and feeds no verdict; chord fit per track
comes from the existing `melodyChordFitByTrack`. No key estimator, no change to `promptAdherence` or
`evaluateStructureAdherence`.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX), CMake presets; test drivers in C++ and `cmake -P` (no new Python).

**Primary Dependencies**: mg_core only (analysis, mgl, theory, workspace legacy import); mg_studio_cli and mg_mcp link
mg_core; no Qt in any new code.

**Storage**: none (read-only; inputs are files or an opened project).

**Testing**: CTest: `core.r6_adherence_planted` (mg_core_tests program, Qt-free), `mcp.r6_evaluate_adherence`
(mg_core_tests program linking mg_mcp, Qt-free), `cli.r6_studio_adherence` (`cmake -P` driving `midigenesis_ws` and
`midigenesis_studio_core`, golden reports).

**Target Platform**: Windows x64 native.

**Project Type**: library + CLI + MCP tool.

**Performance Goals**: one report on a 40-bar fixture well under 5 s (one plan compile plus linear scans).

**Constraints**: offline, deterministic (byte-identical JSON for identical inputs), read-only, no paths in output (file
name and sha256 only), no new exit codes.

**Scale/Scope**: plans up to the MGL 256 KiB limit; briefs up to 1 MiB (studio request limit).

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | MSVC + CMake presets only; Release build in slot, gate builds the rest. PASS |
| II Offline, deterministic core | No provider, no network; mg_core addition is Qt-free and deterministic. PASS |
| III Modular engines, safe integrations | Wraps existing analysis API; MCP tool stays read-only with a strict closed schema. PASS |
| IV Verified MIDI correctness | Score read through the existing legacy readers; no MIDI writer change. PASS |
| V Test-first, evidence | Three named tests written before the code; evidence under `.autonomy/evidence/MG-668/`. PASS |
| VI Honest quality claims | Report states it is adherence, not quality; chord-fit threshold marked `uncalibrated`. PASS |
| VII Provenance, privacy, MIT | Fixtures are the frozen R6-004 set (provenance in README); outputs carry no paths. PASS |

Re-check after design: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/668-mg-668-adherence-instrument-in-the-studio-cli-and-mcp/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/adherence-instrument.md
├── checklists/
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/analysis/brief_adherence.h   # + AdherenceTargets, plan/brief readers, adherenceInstrumentJson
src/analysis/brief_adherence.cpp                 # + the instrument report (wraps promptAdherence,
                                                 #   evaluateStructureAdherence, estimateKey, melodyChordFitByTrack)
src/cli/studio_adherence.cpp                     # studio command handler + catalog record (glob-collected)
src/cli/studio_core.cpp, studio_core.h           # forward --brief/--plan; --score opens the song; register command
src/mcp/evaluation_tools.cpp                     # evaluate.adherence: optional `plan`, output `instrument`
docs/lab/engineering/rounds/round6/contracts/adherence.md   # tolerances per field (Q1)
docs/lab/reference/cli/studio-cli.md, docs/lab/reference/cli/command-catalog.md         # command row; regenerated catalog page
tests/r6_adherence.cmake                         # core.r6_adherence_planted, mcp.r6_evaluate_adherence
tests/core_standalone/r6_adherence_planted_check.cpp
tests/core_standalone/r6_evaluate_adherence_check.cpp
tests/cli/studio/adherence/r6_studio_adherence.cmake
tests/fixtures/r6_adherence/*.json               # golden reports (planted cases)
tests/fixtures/mcp/interop/tools.catalog.txt     # evaluate.adherence schema hash updated
```

**Structure Decision**: the report builder lives in mg_core next to the Round 5 brief-adherence route it extends, so the
CLI and MCP print the same object from one implementation (reversible lead decision; the prompt named only the two
thin hosts, but two copies of the comparison would drift).

## Design

1. **Inputs**. Brief: JSON text, either `midigenesis.r6.brief_targets.v1` (R6-004/R6-245 sidecars; values plus
   `stated_in_text`) or `midigenesis.brief/1` (existing parser; tempo, key, meter, duration_seconds, sections).
   Plan: MGL text or JSON loaded with the existing plan loader; declared TEMPO (first), METER (first), KEY, SECTIONs;
   compiled once with seed 1 to obtain its chord map and realised length in bars. Score: the composition of the opened
   song (`--score`/`--input` file realised by the legacy readers, or `--project` branch head; MCP: project or
   candidate).
2. **plan_vs_brief** (only with a brief): tempo, metre, key (declared vs declared), length (bars, or seconds for a
   `brief/1` duration), sections (count; bars per section by order; labels reported, not judged).
3. **score_vs_plan**: tempo and metre from the wrapped `promptAdherence` items (verdict as shipped; margin added);
   key from the notes-only estimate vs the plan key (never the declared key, never the chord map); length in bars from
   the score's end tick (ceil of the bar position) vs the plan's realised length, within one bar; sections from the
   wrapped `evaluateStructureAdherence` (`section.exists`/`section.bars` items) plus the count margin; chords: every
   plan chord vs the score chord sounding at the same tick (root and pitch-class set), margin = mismatches.
4. **realised_key** `{evidence: "notes_only", key, confidence, rule}` and **shipped**
   `{evidence: "notes_and_final_chord", key, confidence, label: "shipped"}`; confidence = the estimator's correlation.
   Rule: major/minor plan keys need tonic and mode family equal; other modes compare the estimate's scale pitch-class set
   with the plan mode's set (rule `pitch_class_set`).
5. **chord_fit**: per pitched non-drum track `{track, role, notes, chord_tone_time, strong_beat_chord_tones,
   in_scale_time, pass, margin}` with threshold 0.5 on chord_tone_time, marked `threshold_status: "uncalibrated"`;
   no chord map: `pass: null`, `reason: "no chord map"`. Chord fit is reported, and does not enter `outcome`
   (descriptive until calibrated).
6. **outcome**: `pass` when every judged field of plan_vs_brief and score_vs_plan passes (null fields are skipped),
   else `fail`; `failed_fields` lists `<part>.<field>`.
7. **Studio command** `adherence`: params `{plan (required), brief, branch}` closed schema; `--score FILE` opens the
   song like `--input` and is refused with `--project`/`--input` (`studio.usage.song`). Files named by last path
   component and sha256. Errors per FR-012. Catalog examples: `--plan {song} --score {song}` (exit 0) and a missing
   plan (exit 2).
8. **MCP**: `evaluate.adherence` gains optional `plan` (string, MGL, 256 KiB) and output `instrument`. Rules: without
   `plan` exactly one of `brief`/`mgl` as before; with `plan` at most one of `brief`/`mgl` (the `mgl` brief is then read
   as targets too). Tool count unchanged; schema hash in tools.catalog.txt updated.

## Assumptions

- The plan's chord map does not depend on the compile seed (HARMONY is deterministic); seed 1 is used and checked by
  the core test (seed 1 vs seed 2 chord maps equal on main-01).
- Section names: compared case-folded with space and underscore equal; reported only.
- Score length in bars: bar index of the end tick, rounded up when inside a bar.
- Chord-fit threshold 0.5 is uncalibrated and descriptive; E02/E03 may calibrate it later (new MG id).
- A MIDI score without chord map yields `chords.pass: null` and chord fit `pass: null`.

## Known issues

- The notes-only estimator knows only major and minor profiles; modal plans use the pitch-class-set rule, which
  cannot tell a mode from its relative major (documented in the contract).
- `brief/1` prompt texts are compiled offline by the existing compiler; only the fields it extracts are compared.

- Analyze U1 (MEDIUM): the baseline key verdict depends on the notes-only estimate being right for the chosen
  fixture; the tests pin the estimate on the fixtures they use and never relax the rule to make a baseline pass.
- Analyze I1, C1 (LOW): MCP errors carry the core codes `adherence.plan.*`/`adherence.brief.*`; byte identity across
  hosts is checked by the CLI test only.

## Complexity Tracking

None.
