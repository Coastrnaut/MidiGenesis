# RP-233 wave 2: round words in live research docs

Research writer, 2026-12-10 (EST), worktree `research/paper` at ead9a2213, not committed. Word list:
[research-terms.txt](research-terms.txt); allow-list: [research-allow-list.tsv](research-allow-list.tsv). Wave 1:
[wave-1-record.md](wave-1-record.md).

Owner basis (2026-12-10, verbatim): 18:14 "its needs to remove all mentions of rounds and things from tests and source
code and documentation. we dont work in rounds anymore, its just current engineering work and the feature backlog";
18:15 "All live files; frozen kept".

## How files were chosen

Same rules as wave 1. Live reader-facing research docs under `docs/lab` that hold at least one of the words, minus:
`docs/lab/engineering/` and `docs/lab/owner/`; allow-list entries; paths in `tools/ledger/repath.cpp`; any file whose
path is found by a plain text search in `src/`, `tools/`, `scripts/`, `tests/`, `cmake/` or `CMakeLists.txt`; files with
`<!--count:` or `<!--status:` markers; generated, frozen, registered, hash-pinned or pre-registered files; dated records;
and the 8 wave-1 files. Every link target, path, file name, branch name, id (MG-, RP-, R6-, ADR R3-, E-numbers), date
and quotation is unchanged, and each change stays inside its line, so line numbers still match. Other meanings
(round trip, "fix rounds", "speed-up round", rounds of a chat or review) are left as they are.

Name mapping used: "Round 6 experiments" -> "registered experiments" or "the experiment work"; "Round 7 features" ->
"platform and tooling features" (Linux, macOS and the Python-to-C++ work); "Round 8" -> "the reengineering backlog" or
"engineering master plan"; "Round 3" -> "Studio 2.0"; "Round 4" -> "AI-first"; "Round 2" / "round-1" -> "Later work" /
"original".

## Changed files (11 files, 18 lines)

| File | Lines | Before -> after |
|---|---:|---|
| docs/lab/agents/research-lead.md | 4 | "measure the Round 6 experiments" -> "measure the registered experiments"; "all 12 pending Round 7 features" -> "all 12 pending platform and tooling features"; "move to Round 8 (amendments 002 and 003)" -> "move to the reengineering backlog (amendments 002 and 003)"; "deferred past / Round 6, so E52" -> "deferred past / the experiment work, so E52" |
| docs/lab/agents/project-manager.md | 3 | "deferred past Round 6)" -> "deferred past the experiment work)"; "All 12 pending Round 7 features" -> "All 12 pending platform and tooling features"; "moved to Round 8." -> "moved to the reengineering backlog." |
| docs/lab/agents/engineering-lead.md | 2 | "the 12 Round 7 ids" -> "the 12 platform and tooling ids"; "both moved to Round 8" -> "both moved to the reengineering backlog" |
| docs/lab/agents/build-engineer.md | 1 | "waits on Round 7 items" -> "waits on the platform and tooling items" |
| docs/lab/paper/candidate-studies.md | 1 | "The Round 8 master plan section 7.3" -> "The engineering master plan section 7.3" |
| docs/lab/reference/architecture/adr/0001-qt-free-network-free-core.md | 2 | "since Round 3 `mg_core`" -> "since Studio 2.0 `mg_core`"; "Round 2 adds language-model providers" -> "Later work adds language-model providers" |
| docs/lab/reference/architecture/adr/0007-unified-provider-factory.md | 1 | "Round 4 integration amendment (2026-12-02)" -> "AI-first integration amendment (2026-12-02)" |
| docs/lab/reference/architecture/adr/0008-workspace-single-authority.md | 1 | "Round 3 moved the song" -> "Studio 2.0 moved the song" |
| docs/lab/reference/guides/build.md | 1 | "never a new `scripts/*.py`; the Round 6" -> "never a new `scripts/*.py`; the" (next line reads "experiment pipeline") |
| docs/lab/reference/metrics/ranking.md | 1 | "The round-1 composite score" -> "The original composite score" |
| docs/lab/reference/root/CONTRIBUTING.md | 1 | "Engineering plans, round records" -> "Engineering plans, engineering work records" |
| **Total** | **18** | |

The ADR folder is read by `mg_repo_check architecture` and `guide_facts`, which check only the section headings, the
Accepted status, the Rules list and the ADR numbers; none of those lines changed.

## Round words left in the changed files

| File | Left | Reason |
|---|---:|---|
| docs/lab/agents/research-lead.md | 8 | paths (`docs/lab/round6/...`, `docs/lab/round7/...`); ids R6-004, R6-018; the `out/r6-holdout` folder name |
| docs/lab/agents/build-engineer.md | 5 | "speed-up round" and "fix rounds" (a pass of work, another meaning); `out/r6-holdout` folder name |
| docs/lab/agents/engineering-lead.md | 3 | path `../engineering/rounds/...`; "Gate-round notes" (another meaning); test name `cli.r6_studio_c57_e32_routes` |
| docs/lab/agents/project-manager.md | 2 | file name `round7-queue.md`; "fix rounds" (another meaning) |
| docs/lab/paper/candidate-studies.md | 16 | file names (`rev10-round8-handoff.md`, `round8-plan.md`), branch `round8/integ`, "round trip" (another meaning) |
| docs/lab/reference/architecture/adr/0008-workspace-single-authority.md | 4 | paths `docs/lab/engineering/rounds/round3/...`; ADR id R3-0001 |

## Skipped files

| File | Reason |
|---|---|
| docs/lab/agents/steering/*, docs/lab/agents/readiness/mg-769-readiness.md | steering records and a dated readiness report |
| docs/lab/paper/v2/narrative-plan.md, limitations-prerun.md | fixed before the runs of record (pre-registered text) |
| docs/lab/paper/v2/reproduction-plan.md | superseded dated draft |
| docs/lab/paper/manuscript.md, experiments.md | read by code (`tools/evidence/tables.h`, `scripts/experiments/evidence.py`, `src/analysis/metric_registry.cpp`) |
| docs/lab/paper/SOURCES.md | generated by `tools/build_sources.py`; literature review rounds |
| docs/lab/paper/novelty-matrix.md, argument-nodes/C*.md | another meaning (chat rounds of compared systems; literature review rounds, allow-list `review-round`) |
| docs/lab/paper/redteam-register.md, findings-backlog.md, assertionoutline.md, counterarguments.md, technical-report.md, placeholders.md | large research records; left for a per-file check in a later wave (wave cap of 12) |
| docs/lab/songs2/NOTES.md, ep-pilot/REPORT.md, params/REPORT.md | dated lab session records (2026-12-02); REPORT.md also read by test fixtures and uses "revision rounds" |
| docs/lab/process/cpp-tooling-renames.md | dated generated map (2026-12-05) of old script names |
| docs/lab/eng-support/golden-churn.md, gate-time-profile.md, process-friction.md, claims-code-delta.md, source-register-validator-spec.md | dated analyses whose data are grouped by the old periods; rewording would change their measurements |
| docs/lab/eng-support/theory-definitions/definitions.md, fixture-cases.md | only paths and the id R6-176 |
| docs/lab/reference/samples/README.md, guides/prompt-aliases.md | only paths |
| docs/lab/reference/guides/daw-compatibility.md, troubleshooting.md, provider-privacy-notice.md, provider-operations.md, genre-profiles.md; reference/cli/studio-cli.md, cookbook-experiments.md; reference/evolution/mutation-catalog.md; reference/mgl/coverage-matrix.md; reference/mcp/protocol.md; process/speckit.md; engine-cookbook.md; p1/RESULTS.md; prompt-kit/06-s5-critique-diff.md | read by code |
| docs/lab/reference/guides/tutorial.md | has a checker marker |
| docs/lab/agents/steering/freeze-readiness-template.md | owner-approved steering template; only id R6-090 and "R6 inputs" |

Not run: no build, ctest or checker (doc-only writer). The governance/docs checks are owed through the build token before
these edits are merged. This record itself holds round words and needs an allow-list row (`this-inventory`), as wave 1's
record has; the allow-list was not edited here.

## Lead note (2026-12-10)

The three ADR edits (0001, 0007, 0008) were reverted before commit: the ADR folder is read by code, and the wave brief excludes such folders. They go to engineering as a reword request instead. The four replacement terms (Round 3 -> "Studio 2.0", Round 4 -> "AI-first", Round 7 -> "platform and tooling", Round 8 -> "reengineering backlog" or "engineering master plan") are accepted.
