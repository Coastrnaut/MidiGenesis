# RP-233 wave 1: round words in live research docs

Research writer, 2026-12-10 (EST), worktree `research/paper` at d39a5fc3f, not committed. Word list:
[research-terms.txt](research-terms.txt); allow-list: [research-allow-list.tsv](research-allow-list.tsv).

Owner basis (2026-12-10, verbatim): 18:14 "its needs to remove all mentions of rounds and things from tests and source
code and documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog";
18:15 "All live files; frozen kept".

## How files were chosen

Reader-facing research docs under `docs/lab` (README, index and guide files first) that hold at least one of the 27
words. A file was skipped when any of these holds: it is under `docs/lab/engineering/` or `docs/lab/owner/`; it is on
the allow-list or in `tools/ledger/repath.cpp`; its path is found by a plain text search in `src/`, `tools/`, `scripts/`,
`tests/` or `cmake/`; it is generated, frozen, hash-pinned or a dated record. Every link target, path, id (MG-, RP-,
R6-, E-numbers), date and quotation is unchanged, and each change stays inside its line, so line numbers still match.
A path or link text that is a file name (for example `round2-families.md`) stays as written.

## Changed files (8 files, 20 lines)

| File | Lines changed | Before -> after |
|---|---:|---|
| docs/lab/paper/README.md | 3 | "The Round 6 registration of 42 entries" -> "The experiment registration of 42 entries"; "The registered Round 6 deviation log" -> "The registered deviation log of the experiments"; "The Round 6 holdout is sealed" -> "The experiments' holdout is sealed" |
| docs/lab/agents/README.md | 2 | "through the Round 7 close-out" -> "through the platform and tooling close-out"; link text "Round 7 research proposal" -> "follow-up research proposal" (target `steering/round7-research-design.md` unchanged) |
| docs/lab/reference/README.md | 1 | "Plans, round records, release" -> "Plans, engineering work records, release" |
| docs/lab/reference/metrics/README.md | 2 | "the frozen round-1 baseline" -> "the frozen baseline"; "The round-2 families in detail" -> "The metric families in detail" |
| docs/lab/reference/guides/engines.md | 5 | "(unchanged since round 1)" -> "(unchanged since the first version)"; "the Round 6 E01 determinism census" -> "the E01 determinism census"; "Round 2 uses general-purpose language models" -> "MidiGenesis uses general-purpose language models"; "models were removed in round 2** (MG-138)" -> "models were removed** (MG-138)"; "The historical round-1 candidate list" -> "The historical candidate list" |
| docs/lab/reference/guides/regression-library.md | 1 | "round-1 songs" -> "baseline songs" |
| docs/lab/reference/architecture/boundaries.md | 5 | "the MG-009 (Round 1) picture; the Round 2 table" -> "the original MG-009 picture; the MG-143 layer table"; "For the Round 3 picture" -> "For the Studio 2.0 picture"; heading "Round 2 layers (MG-143)" -> "Layers (MG-143)" (no link points at the old heading anchor); "Round 2 adds the Music Genesis Language" -> "MG-143 adds the Music Genesis Language"; "since Round 3 also workspace" -> "since Studio 2.0 also workspace" |
| docs/lab/eng-support/theory-definitions/README.md | 1 | "input for the Round 6 engineering feature MG-725" -> "input for the engineering feature MG-725" |
| **Total** | **20** | |

## Round words left in the changed files

| File | Left | Reason |
|---|---:|---|
| docs/lab/paper/README.md | 13 | paths (`../round6/...`, `../engineering/rounds/round6/...`); ids (R6-090); the section "Merged from docs/lab/paper/v2/README.md" states its text is moved unchanged, so its "Round 6 evidence pack", "Round 7 migration" and "round 2 / round 3" review-grade words stay with it |
| docs/lab/agents/README.md | 4 | paths (`round7-research-design.md`, `rounds/post-experiments-sweep.md`); the `out/r6-holdout` folder name |
| docs/lab/reference/guides/engines.md | 4 | paths (`../../round6/...`, `rounds/archive/round1-neural-candidates.json`); the quoted product message "legacy neural engine removed (round 2)" is printed by `src/ai/ai.cpp` and changes only with the code |
| docs/lab/reference/guides/regression-library.md | 3 | "round-trip" (another meaning); path `round1-baseline.json` |
| docs/lab/reference/metrics/README.md | 2 | link text and path `round2-families.md` |
| docs/lab/eng-support/theory-definitions/README.md | 2 | id R6-176; path `rounds/round6/contracts/...` |

## Skipped files

| File | Reason |
|---|---|
| docs/lab/README.md | shared with engineering (RP-235 wave W6 needs engineering's agreement); its paths are also cited widely |
| docs/lab/reference/root/README.md | its status section uses the `<!--status:round-->Round N` marker format that the `claims_docs` checker reads, and its counts are a dated per-round snapshot |
| docs/lab/paper/argument-map.md | review-round ids and literature review rounds (allow-list `literature-review-round`) |
| docs/lab/songwriter-guide.md | read by code (`src/orchestration/prompt_kit.cpp`, `tests/core_standalone/songwriter_guide_check.cpp`) |
| docs/lab/macos.md | read by code (35 references) |
| docs/lab/reference/guides/quickstart.md, professional.md, workspace-format.md, song-and-album.md, developer-architecture.md, ai-composer.md, workspace-cli.md, visual-bridge.md | read by code (`tools/repo_check/checks/*`, `cmake/MidiGenesisInstall.cmake`) |
| docs/lab/reference/metrics/metric-catalog.md | generated by `metric_tool write-docs`; changes only through its generator |
| docs/lab/reference/cli/command-catalog.md, studio-action-audit.md | read by code |
| docs/lab/engineering-plan.md, production-strategy.md, ai-songwriting-agenda.md | read by code |
| docs/lab/pipeline-map.md | only a path (`docs/round4/role-toolsets.md`) |
| docs/lab/literature-llm-composition.md, docs/lab/design/orchestration/critique-iteration.md, rhythm-specialist.md, bass-specialist.md | another meaning (iteration rounds, round-robin, the product's `max_rounds`) |
| docs/lab/round6/e17-transition-variants/README.md | paths only; folder of gated-spec names |
| docs/lab/process/stale-script-refs-rp181.md, rp186-engineering-followup.md, cleanup-2026-12/* | dated records (allow-list `dated-record` for cleanup-2026-12/) |
| docs/lab/process/documentation-modernization.md | allow-list `parked` |
| docs/lab/eng-support/* other than theory-definitions/README.md | dated analyses and agent reports; left for a later wave after a per-file check |
| docs/lab/research-review-audit/**, docs/lab/round7/, docs/lab/round8/ | dated records and inventories (allow-list) |

Not run: no build, ctest or checker (doc-only writer). The governance/docs checks are owed through the build token before
these edits are merged.
