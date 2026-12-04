# Implementation Plan: Frozen brief and fixture sets

**Branch**: `feat/mg-659-frozen-briefs` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/659-mg-659-frozen-brief-and-fixture-sets/spec.md`

## Summary

MG-659 (R6-004) writes the frozen main input set of Round 6: 24 paraphrased prose briefs (8 genres x 3
stacked-constraint levels) whose targets are drawn from seed 20261203, 24 target sidecars valid against the R6-245
schema, 24 MGL songs written for the project (song NN realises brief NN), the planted-transform seed list and a
manifest (sha256 per file, one set hash, run seeds, authorship, and the R6-245 seal file by hash). A standard-library
Python check, registered as `governance.r6_fixture_manifest`, recomputes everything, redraws the targets, compares
songs with sidecars, guards the sealed holdout and detects a fixture change after a recorded registered run. Data,
tests and docs only: no src/ code, no CMake change beyond registering the test.

Traceability: docs/lab/round6/inventory.md §C01 (rows R1 and R4; candidate work "matched three-arm run on 24
briefs" and "prose-to-targets fidelity, paraphrased briefs (not the X2 template)"); ledger record MG-659 (R6-004,
batch 4, theme T1) in docs/lab/engineering/rounds/round6/id-map.json; predecessors MG-644 (R6-001), MG-649 (R6-245).

## Technical Context

**Language/Version**: Python 3 standard library, run with `python -I`; MGL 1 text for the songs; Markdown and JSON.

**Primary Dependencies**: none beyond the standard library; the check imports the schema validator of the MG-649
check (tests/r6/holdout_sealed/check_holdout_sealed.py, `validate`) so both sets validate with one implementation.

**Storage**: files under tests/fixtures/r6/ (committed, `-text` so hashes are taken on LF bytes).

**Testing**: CTest `governance.r6_fixture_manifest` (planted-defect self-test, then repository mode); authoring-time
MGL validation of every song with the existing offline validator (MCP `mgl.validate`, offline, no build in the slot).

**Target Platform**: Windows x64 (CTest via the windows-msvc-release preset); the check is build-independent.

**Project Type**: research-only fixture data plus a governance check.

**Performance Goals**: the check (self-test plus repository mode) finishes in under 60 s; timeout 300 s.

**Constraints**: offline, zero outbound connections, 0 USD; Qt-free core untouched (no src/ change); never open
{main}/out/r6-holdout; never modify tests/fixtures/r6/holdout/sealed.sha256 or the schema.

**Scale/Scope**: 24 briefs, 24 sidecars, 24 songs, 1 seed list (168 entries), 1 manifest, 1 README.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: CTest on the windows-msvc-release preset; no new toolchain. |
| II Offline, deterministic core | Pass: no src/ change; the check is offline and deterministic (fixed seed 20261203). |
| III Modular engines, safe integrations | Pass: no provider, no network. |
| IV Verified MIDI correctness | Pass: songs validated with the product validator; no MIDI produced here. |
| V Test-first, evidence | Pass: the self-test plants every defect before the fixtures exist; evidence under .autonomy/evidence/MG-659/. |
| VI Honest quality, no unsupported claims | Pass: fixtures are declared LLM-written plans; no originality guarantee is claimed, only provenance and "not derived from any song". |
| VII Provenance, privacy, licence | Pass: provenance per file; no credentials; MIT licence untouched. |

Post-design re-check: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/659-mg-659-frozen-brief-and-fixture-sets/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/fixture-manifest.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/fixtures/r6/
├── manifest.json                         # deliverable: hashes, set hash, seeds, authorship, holdout seal
├── README.md                             # provenance per file, draw procedure, usage rules
├── brief-targets.schema.json             # R6-245 (unchanged, listed by hash)
├── holdout/sealed.sha256                 # R6-245 (unchanged, listed by hash)
└── main/
    ├── briefs/main-01.md .. main-24.md
    ├── sidecars/main-01.targets.json .. main-24.targets.json
    ├── songs/main-01.mgl .. main-24.mgl
    └── planted-transform-seeds.json
tests/r6/fixture_manifest/
├── draw_targets.py                       # seeded target draw (seed 20261203), writes/redraws sidecar values
└── check_fixture_manifest.py             # governance check: --self-test, --all, --write-manifest
tests/governance/CMakeLists.txt           # registers governance.r6_fixture_manifest
.gitattributes                            # tests/fixtures/r6/main/** and manifest.json -text
.autonomy/evidence/MG-659/                # command, exit code, log sha256, revision
```

**Structure Decision**: the main set lives under tests/fixtures/r6/main/ so it never mixes with the R6-245 holdout
folder (where the holdout check refuses any path but sealed.sha256) and so one `-text` attribute covers it.

## Design

1. **Target draw (FR-004)**: `random.Random(20261203)`; genres in fixed order (pop, rock, jazz, folk, ambient, house,
   hiphop, chamber), levels 1..3; brief number = 3 x genre index + level. Per brief, in this order: tempo =
   `randrange(lo, hi + 1)` from the genre range, metre = `choice(genre metres)`, key = `choice(genre keys)`, form =
   `choice(genre forms)`. Repeated section names get " 1", " 2" suffixes. length = sum of section bars. The genre
   tables live in draw_targets.py and are copied into README.md.
2. **Stacked levels (FR-003)**: level 1 states tempo, metre and key; level 2 also the length; level 3 also the
   sections. `stated_in_text` follows the level exactly.
3. **Prose check (FR-003)**: tempo: the integer appears as a token; metre: the literal `N/D` or a listed alias
   (4/4 "common time", "four beats to the bar"; 3/4 "waltz time", "three beats to the bar"; 6/8 "six-eight");
   key: tonic (letter plus `#`/"sharp" or `b`/"flat") followed by the mode word; length: `<n> bars` or
   `<n>-bar`/`<n> measures` (and, when not stated, the `<n> bars` phrase must be absent); sections: each section's
   base name is found in order and its bar count appears within 60 characters of it.
4. **Paraphrase guard (FR-001)**: no normalised sentence of 6 or more words (digits masked) occurs in two briefs.
5. **Songs (FR-005)**: hand-written MGL 1; section names are the sidecar names upper-cased with spaces as `_`;
   KEY is `TONIC_MODE`; TEMPO and METER as drawn. The check parses KEY, the first TEMPO, the first METER and the
   SECTION lines and compares with the sidecar. Each song starts with `//` provenance lines.
6. **Seed list (FR-006)**: seed = 20261203 + 1000 x (transform index + 1) + song number, transforms in the order
   transpose, re_rhythm, ornament, inner_voice, reharmonise, fragment, augment; the check recomputes it.
7. **Manifest (FR-007)**: see contracts/fixture-manifest.md; set hash = sha256 of the sorted
   `<sha256>  <path>` lines joined with LF (the R6-245 convention).
8. **Holdout guard (FR-008)**: manifest seal sha256 and set hash equal the seal file; no main fixture hash appears
   in the seal; no path but sealed.sha256 under holdout/. The seal is parsed, never the sealed files.
9. **Registered-run guard (FR-009)**: every JSON file under docs/lab/engineering/rounds/round6/results/ with a
   top-level `fixture_set_sha256` (or `fixture_manifest_sha256`) is compared with the current values; a mismatch
   passes only when a `deviations.md` in the same folder or its parent names the current hash.
10. **Originality guard (FR-010)**: refuses "in the style of", "sounds like", "cover of", "like the song",
    "a la"/"à la" in briefs and songs; every brief and song carries the provenance line.
11. **Self-test (FR-011)**: copies tests/fixtures/r6 and a results folder to a temporary directory and plants each
    SC-004 defect; each must fail; the clean copy must pass.

## Assumptions

- Holdout count is the built one (30 briefs, 30 sidecars, 12 songs); the check reads counts from the seal file's
  line patterns and records them in the manifest.
- The author is this Claude Code agent session, model id `claude-opus-5-5`, date 2026-12-04.
- R6-002 (runner) records `fixture_set_sha256` in result manifests; R6-004 documents the key in its contract.
- Run seeds: 20261203 + k for k = 0..9; bootstrap seed 20261203 (experiments-r6.md general rules).
- Songs are validated against the product validator at authoring time; full compile and lint run in experiments on
  the R6-230 evidence build, not here (research-only kind, no native build).

## Known issues

- MEDIUM (analyze C1): constitution V names a native Debug/Release build; this research-only feature builds
  nothing (preamble P5, owner B6 and 2026-12-04 gate rules); the lead's batch gate builds Release and the core.
- LOW (analyze A1): the 60 s runtime goal is plan-only; the CTest TIMEOUT 300 bounds it.

## Complexity Tracking

None: no constitution violation.
