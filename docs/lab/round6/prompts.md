# Round 6 Spec Kit prompts (RP-161)

One file for all Round 6 features (owner 2026-12-03). Each `## R6-NNN` section is an agent brief followed by eight ready-to-paste prompts, one per Spec Kit skill in order. Rendered from the feature table by `docs/lab/round6/tools/build_proposal.py`; edit the table, not this file. Replace R6-NNN with the MG id the lead assigns.

Checklist rule for every feature: tick and fix checklists right after /speckit-checklist and before /speckit-analyze; 0 unchecked items at merge.

## Index

- [R6-001 - Round 6 tooling bootstrap](#r6-001) (T1, research-only, offline)
- [R6-002 - Preregistered experiment runner](#r6-002) (T1, build, offline)
- [R6-003 - Build provenance in manifests and per-revision engine version](#r6-003) (T6, build, offline)
- [R6-004 - Frozen brief and fixture sets](#r6-004) (T1, research-only, offline)
- [R6-005 - analyze --all --seeds](#r6-005) (T2, build, offline)
- [R6-006 - Per-metric validity record](#r6-006) (T2, build, offline)
- [R6-007 - Adherence instrument in CLI and MCP](#r6-007) (T2, build, offline)
- [R6-008 - Originality screen as a product command](#r6-008) (T2, build, offline)
- [R6-009 - Plan replay and reproduce for MGL songs](#r6-009) (T6, build, offline)
- [R6-010 - Objective-conflict diagnostic, Chebyshev ranking and unknown policy](#r6-010) (T12, build, offline)
- [R6-011 - Lab command surface for library-only capabilities](#r6-011) (T2, build, offline)
- [R6-012 - Recurrence ceilings and guards on campaigns](#r6-012) (T7, build, offline)
- [R6-013 - TENSION and CADENCE realisation](#r6-013) (T7, build, offline)
- [R6-014 - Boundary-aware engines and seam metrics](#r6-014) (T7, build, offline)
- [R6-015 - Parameter integrity: density, energy and integer checks](#r6-015) (T7, build, offline)
- [R6-016 - Development detector](#r6-016) (T7, build, offline)
- [R6-017 - Brief-constraint re-check gate](#r6-017) (T4, build, offline)
- [R6-018 - Planted-transform suite](#r6-018) (T5, build, offline)
- [R6-019 - All-voices fingerprints and inner-voice motif search](#r6-019) (T5, build, offline)
- [R6-020 - E04 detector calibration run](#r6-020) (T5, experiment, offline)
- [R6-021 - E05 validator error-rate study](#r6-021) (T5, experiment, offline)
- [R6-022 - E01 cross-compiler and cross-machine determinism](#r6-022) (T6, experiment, offline)
- [R6-023 - Archive data-only renders and cross-version fixture](#r6-023) (T6, build, offline)
- [R6-024 - E16 re-realisation of recorded LLM plans](#r6-024) (T6, experiment, offline)
- [R6-025 - CLI and MCP promote and merge](#r6-025) (T14, build, offline)
- [R6-026 - E08 kill-and-recover over real histories](#r6-026) (T14, experiment, offline)
- [R6-027 - Package export fidelity report](#r6-027) (T8, build, offline)
- [R6-028 - E07 MIDI roundtrip and optional third-party reader](#r6-028) (T8, experiment, offline)
- [R6-029 - Note-level section locks and declared scope](#r6-029) (T11, build, offline)
- [R6-030 - Semantic merge check](#r6-030) (T11, build, offline)
- [R6-031 - E06 X4b edit-contract experiment](#r6-031) (T11, experiment, offline)
- [R6-032 - Mock LLM provider for dry runs](#r6-032) (T4, build, offline)
- [R6-033 - E14 mocked provider fault grid](#r6-033) (T9, experiment, offline)
- [R6-034 - Single-agent arm](#r6-034) (T4, build, offline)
- [R6-035 - Direct-notes and checked-LLM arms](#r6-035) (T4, build, offline)
- [R6-036 - Seeded-fault diagnosis harness](#r6-036) (T4, build, offline)
- [R6-037 - Repair, resample and self-critique arms](#r6-037) (T4, build, offline)
- [R6-038 - E18 RQ01 plan vs direct notes vs checked LLM (capped)](#r6-038) (T4, experiment, capped)
- [R6-039 - E19 RQ04 roles vs single agent (capped)](#r6-039) (T4, experiment, capped)
- [R6-040 - E20 RQ05 seeded-fault diagnosis (capped)](#r6-040) (T4, experiment, capped)
- [R6-041 - E21 repair vs resample vs self-critique (capped)](#r6-041) (T4, experiment, capped)
- [R6-042 - E22 local Qwen configuration spread](#r6-042) (T4, experiment, local-model)
- [R6-043 - Audit telemetry fields and audit export](#r6-043) (T9, build, offline)
- [R6-044 - Pin-model option](#r6-044) (T9, build, offline)
- [R6-045 - Requested-form completion check, cap-hit counters and retry alignment](#r6-045) (T9, build, offline)
- [R6-046 - E13 telemetry and stored-attempt mining](#r6-046) (T9, experiment, offline)
- [R6-047 - Tool-result redaction and loopback-bind check](#r6-047) (T10, build, offline)
- [R6-048 - E15 canary egress test](#r6-048) (T10, experiment, offline)
- [R6-049 - Human-referenced bands and style-band diagnosis](#r6-049) (T12, build, offline)
- [R6-050 - E09 seed variance](#r6-050) (T12, experiment, offline)
- [R6-051 - E10 composite exploitation probe](#r6-051) (T12, experiment, offline)
- [R6-052 - E11 X7b selection comparison and missingness audit](#r6-052) (T12, experiment, offline)
- [R6-053 - E02 plan ablation suite](#r6-053) (T3, experiment, offline)
- [R6-054 - E03 X3b parameter adherence](#r6-054) (T7, experiment, offline)
- [R6-055 - E17 seam baseline](#r6-055) (T7, experiment, offline)
- [R6-056 - Album checks: palette, signature, arc baseline and order profiles](#r6-056) (T13, build, offline)
- [R6-057 - E12 RQ18 offline album experiment](#r6-057) (T13, experiment, offline)
- [R6-058 - Evidence bridge to the paper](#r6-058) (T1, research-only, offline)
- [R6-059 - Round 6 scripted journeys](#r6-059) (T1, build, offline)
- [R6-060 - Round 6 integration and reconciliation](#r6-060) (T1, build, offline)

<a id="r6-001"></a>

## R6-001 - Round 6 tooling bootstrap

- **Goal**: Archive the Round 5 plan, make the Round 6 plan active, extend the ledger with the Round 6 records (`ledger.py extend --round 6`) from docs/lab/round6/ledger-proposal.json with MG IDs assigned and proposal-only keys stripped or kept as notes, Spec Kit binding, evidence index, owner review, handoff and final reconciliation scope
- **Paper claims served**: cross-cutting (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 bootstrap and experiment harness; research-only; offline; MG-643
- **Files and area**: autocreator.md, docs/round6/, scripts/ledger.py, scripts/final_reconcile.py
- **Preregistered hypothesis and analysis**: Behaviour: the ledger accepts the Round 6 records without changing any historical record. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(governance\.|docs\.)"`; All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; every governance and docs check green
- **Data and fixtures**: docs/lab/round6/ledger-proposal.json, docs/lab/round6/prompts.md, docs/lab/round6/experiments-r6.md
- **Null result**: Behaviour not achieved: Any historical record changes, or any Round 6 record fails `ledger.py validate`.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-001 Round 6 tooling bootstrap. Goal: Archive the Round 5 plan, make the Round 6 plan active, extend the ledger with the Round 6 records (`ledger.py extend --round 6`) from docs/lab/round6/ledger-proposal.json with MG IDs assigned and proposal-only keys stripped or kept as notes, Spec Kit binding, evidence index, owner review, handoff and final reconciliation scope. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T1); theme T1 (Experiment harness and evidence flow). Users: the engineering lead, feature agents and the research lead. Scope: files autocreator.md, docs/round6/, scripts/ledger.py, scripts/final_reconcile.py; predecessors MG-643. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-001-round-6-tooling-bootstrap; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-001. Work autonomously and record these documented defaults in Clarifications: Q: Keep the proposal-only keys? A: Move them into `notes` as one line each; keep `speckit_prompts` as a note so agents find their prompts. Q: Copy experiments-r6.md? A: Yes, to docs/round6/experiments-r6.md unchanged; its sha256 is the preregistration freeze reference. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-001. Architecture: Governance-only: Python under scripts/ with `python -I`, no C++ or CMake; follow the Round 5 bootstrap (MG-612) pattern. Files: autocreator.md, docs/round6/, scripts/ledger.py, scripts/final_reconcile.py. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: docs/lab/round6/ledger-proposal.json, docs/lab/round6/prompts.md, docs/lab/round6/experiments-r6.md. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the ledger accepts the Round 6 records without changing any historical record.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-001. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-001. Test-first: write the failing tests governance.*, docs.* before the code, then implement in autocreator.md, docs/round6/, scripts/ledger.py, scripts/final_reconcile.py, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(governance\.|docs\.)"`, write the evidence files (docs/round6/round6-plan.md, docs/round6/ledger-append.json, .autonomy/evidence/<MG>/owner-review.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-001. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-001. No native build: run the Python checks with `python -I` and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-001. Done when: All prior records unchanged; the Round 6 records are pending with predecessors mapped to MG IDs; every governance and docs check green. Evidence files: docs/round6/round6-plan.md, docs/round6/ledger-append.json, .autonomy/evidence/<MG>/owner-review.md. Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T1)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-002"></a>

## R6-002 - Preregistered experiment runner

- **Goal**: One runner for every Round 6 experiment: reads the frozen entry E-NN from docs/round6/experiments-r6.md, refuses to start when the entry's sha256 differs from the registered hash, writes a run manifest (entry hash, binary sha256, compiler full version and flags, seeds, fixture-set hash, start and end UTC), an attempt log with every exclusion and exit code, a deviation log, and a result file with the primary metric, interval, minimum detectable effect and an explicit `outcome: support|null|contrary`
- **Paper claims served**: C20-R3 (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 bootstrap and experiment harness; build; offline; R6-001
- **Files and area**: scripts/r6/, tests/r6/runner/
- **Preregistered hypothesis and analysis**: Behaviour: every Round 6 run is reproducible from its manifest and cannot silently change its analysis after data are seen. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(governance\.r6_runner|governance\.r6_runner_refuses_changed_hash|governance\.r6_runner_null_report)"`; Runner refuses a changed entry hash; manifests carry all listed fields; a planted null fixture produces outcome=null with the MDE stated; tests named here pass
- **Data and fixtures**: Synthetic entries and outcomes in tests/r6/runner/fixtures/ (no music needed).
- **Null result**: Behaviour not achieved: The runner accepts a modified entry, or a result file lacks outcome, interval or MDE.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-002 Preregistered experiment runner. Goal: One runner for every Round 6 experiment: reads the frozen entry E-NN from docs/round6/experiments-r6.md, refuses to start when the entry's sha256 differs from the registered hash, writes a run manifest (entry hash, binary sha256, compiler full version and flags, seeds, fixture-set hash, start and end UTC), an attempt log with every exclusion and exit code, a deviation log, and a result file with the primary metric, interval, minimum detectable effect and an explicit `outcome: support|null|contrary`. Paper claims served (docs/lab/round6/inventory.md rows): C20-R3; theme T1 (Experiment harness and evidence flow). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files scripts/r6/, tests/r6/runner/; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-002-preregistered-experiment-runner; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-002. Work autonomously and record these documented defaults in Clarifications: Q: Python or C++? A: Python with `python -I`, invoking the shipped binaries; it adds no dependency beyond the standard library. Q: Where do results go? A: docs/round6/results/E-NN/ (result.md, manifest.json, attempts.jsonl, deviations.md) plus .autonomy/evidence/<MG>/. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-002. Architecture: Script-only plus ctest registration. Statistics helpers (Wilson, percentile bootstrap 10,000 resamples with seed 20261203, Holm, Wilcoxon signed-rank with exact p for n<=25, Spearman with bootstrap CI) live in scripts/r6/stats.py with unit tests against hand-computed values. Files: scripts/r6/, tests/r6/runner/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Synthetic entries and outcomes in tests/r6/runner/fixtures/ (no music needed). Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: every Round 6 run is reproducible from its manifest and cannot silently change its analysis after data are seen.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-002. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-002. Test-first: write the failing tests governance.r6_runner, governance.r6_runner_refuses_changed_hash, governance.r6_runner_null_report before the code, then implement in scripts/r6/, tests/r6/runner/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(governance\.r6_runner|governance\.r6_runner_refuses_changed_hash|governance\.r6_runner_null_report)"`, write the evidence files (scripts/r6/run_experiment.py, tests/r6/runner/fixtures/, .autonomy/evidence/<MG>/runner-selftest.json), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-002. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-002. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(governance\.r6_runner|governance\.r6_runner_refuses_changed_hash|governance\.r6_runner_null_report)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-002. Done when: Runner refuses a changed entry hash; manifests carry all listed fields; a planted null fixture produces outcome=null with the MDE stated; tests named here pass. Evidence files: scripts/r6/run_experiment.py, tests/r6/runner/fixtures/, .autonomy/evidence/<MG>/runner-selftest.json. Feedback to the paper: Report to the research lead which inventory rows (C20-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-003"></a>

## R6-003 - Build provenance in manifests and per-revision engine version

- **Goal**: Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them from `midigenesis --version --json`; every reproduce and export manifest carries them
- **Paper claims served**: C19-R1, C20-R1 (theme T6, Reproducibility)
- **Phase, kind, cost, predecessors**: Round 6 bootstrap and experiment harness; build; offline; R6-001
- **Files and area**: src/workspace/revision_provenance.cpp, include/midigenesis/workspace/revision_provenance.h, src/cli/version_cli.cpp
- **Preregistered hypothesis and analysis**: Behaviour: a result can name the build that made each revision (C19-R1, C20-R1). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"`; Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `--version --json` prints the four fields
- **Data and fixtures**: Existing workspace fixtures; a two-build fixture made by rewriting the provenance field in a copy.
- **Null result**: Behaviour not achieved: Any revision written after the change lacks a field, or a pre-change project fails to open.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-003 Build provenance in manifests and per-revision engine version. Goal: Record compiler full version, /fp mode, build type and engine version on every committed workspace revision (not only per workspace) and print them from `midigenesis --version --json`; every reproduce and export manifest carries them. Paper claims served (docs/lab/round6/inventory.md rows): C19-R1, C20-R1; theme T6 (Reproducibility). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/workspace/revision_provenance.cpp, include/midigenesis/workspace/revision_provenance.h, src/cli/version_cli.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-003-build-provenance-in-manifests-and-per-revision-e; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-003. Work autonomously and record these documented defaults in Clarifications: Q: Schema migration? A: Additive column with default `unknown`; schema version bump recorded; old projects open read-write. Q: Where does the compiler string come from? A: CMake-generated header with CMAKE_CXX_COMPILER_ID/VERSION and the /fp flag; Qt-free. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-003. Architecture: Core change in mg_core (Qt-free); CMake generates the provenance header at configure time. Files: src/workspace/revision_provenance.cpp, include/midigenesis/workspace/revision_provenance.h, src/cli/version_cli.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Existing workspace fixtures; a two-build fixture made by rewriting the provenance field in a copy. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: a result can name the build that made each revision (C19-R1, C20-R1).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-003. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-003. Test-first: write the failing tests core.r6_revision_provenance, cli.r6_version_json before the code, then implement in src/workspace/revision_provenance.cpp, include/midigenesis/workspace/revision_provenance.h, src/cli/version_cli.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_revision_provenance|cli\.r6_version_json)"`, write the evidence files (fixture project with revisions from two builds, cli.r6_version_json output), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-003. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-003. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_revision_provenance|cli\.r6_version_json)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-003. Done when: Each new revision stores compiler, /fp, build type and engine version; old revisions read as `unknown` without migration errors; `--version --json` prints the four fields. Evidence files: fixture project with revisions from two builds, cli.r6_version_json output. Feedback to the paper: Report to the research lead which inventory rows (C19-R1, C20-R1) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-004"></a>

## R6-004 - Frozen brief and fixture sets

- **Goal**: Create the frozen inputs every experiment uses: 24 prose briefs from the seed family 20261203 (8 genres x 3 stacked-constraint levels, paraphrased, not the X2 template), 24 independent MGL songs written for the project (no copied music, no artist imitation), the planted-transform seed list, and a manifest with sha256 per file and for the set
- **Paper claims served**: cross-cutting (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 bootstrap and experiment harness; research-only; offline; R6-001
- **Files and area**: tests/fixtures/r6/
- **Preregistered hypothesis and analysis**: Behaviour: experiments share one frozen, provenance-recorded input set. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(governance\.r6_fixture_manifest)"`; Manifest hashes match; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose; no fixture is derived from a copyrighted song
- **Data and fixtures**: Written for the project; provenance note per file.
- **Null result**: Behaviour not achieved: A fixture changes after any registered run without a deviation entry.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-004 Frozen brief and fixture sets. Goal: Create the frozen inputs every experiment uses: 24 prose briefs from the seed family 20261203 (8 genres x 3 stacked-constraint levels, paraphrased, not the X2 template), 24 independent MGL songs written for the project (no copied music, no artist imitation), the planted-transform seed list, and a manifest with sha256 per file and for the set. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T1); theme T1 (Experiment harness and evidence flow). Users: the engineering lead, feature agents and the research lead. Scope: files tests/fixtures/r6/; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-004-frozen-brief-and-fixture-sets; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-004. Work autonomously and record these documented defaults in Clarifications: Q: Who writes the songs? A: The feature agent, using MGL and offline engines; each file records how it was made. Q: Brief targets? A: Each brief has a JSON sidecar with the explicit targets used by the adherence instrument (R6-007). Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-004. Architecture: Data and docs only; the governance check verifies the manifest with `python -I`. Files: tests/fixtures/r6/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Written for the project; provenance note per file. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: experiments share one frozen, provenance-recorded input set.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-004. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-004. Test-first: write the failing tests governance.r6_fixture_manifest before the code, then implement in tests/fixtures/r6/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(governance\.r6_fixture_manifest)"`, write the evidence files (tests/fixtures/r6/manifest.json, tests/fixtures/r6/README.md (provenance per file)), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-004. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-004. No native build: run the Python checks with `python -I` and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-004. Done when: Manifest hashes match; every brief states tempo, metre, key, length and section targets as checkable fields alongside its prose; no fixture is derived from a copyrighted song. Evidence files: tests/fixtures/r6/manifest.json, tests/fixtures/r6/README.md (provenance per file). Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T1)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-005"></a>

## R6-005 - analyze --all --seeds

- **Goal**: `midigenesis analyze --all` reports every registered metric (about 110, not 39) with its family and unknown status; `--seeds N` regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval
- **Paper claims served**: C03-R3, C20-R2, C13-R4 (theme T2, Research instruments in CLI and MCP)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/cli/analyze_all.cpp
- **Preregistered hypothesis and analysis**: Behaviour: the whole registry and seed variance are reachable from the shipped CLI (C03-R3, C20-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(cli\.r6_analyze_all|cli\.r6_analyze_seeds)"`; `--all` lists every metric in the registry (count equals registry size); `--seeds 5` output is byte-identical across two runs; unknown values are labelled, never zero
- **Data and fixtures**: Existing engine fixtures.
- **Null result**: Behaviour not achieved: Count differs from the registry, or a metric is silently dropped.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-005 analyze --all --seeds. Goal: `midigenesis analyze --all` reports every registered metric (about 110, not 39) with its family and unknown status; `--seeds N` regenerates N seeds for a generator spec and reports per-metric mean, SD and a percentile bootstrap interval. Paper claims served (docs/lab/round6/inventory.md rows): C03-R3, C20-R2, C13-R4; theme T2 (Research instruments in CLI and MCP). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/cli/analyze_all.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-005-analyze-all-seeds; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-005. Work autonomously and record these documented defaults in Clarifications: Q: Output format? A: JSON lines plus a table; JSON schema in docs/round6/contracts/analyze-all.md. Q: Bootstrap seed? A: 20261203, 10,000 resamples, recorded in the output. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-005. Architecture: CLI only, reusing the metric registry in mg_core. Files: src/cli/analyze_all.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Existing engine fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the whole registry and seed variance are reachable from the shipped CLI (C03-R3, C20-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-005. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-005. Test-first: write the failing tests cli.r6_analyze_all, cli.r6_analyze_seeds before the code, then implement in src/cli/analyze_all.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(cli\.r6_analyze_all|cli\.r6_analyze_seeds)"`, write the evidence files (cli.r6_analyze_all golden JSON), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-005. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-005. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(cli\.r6_analyze_all|cli\.r6_analyze_seeds)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-005. Done when: `--all` lists every metric in the registry (count equals registry size); `--seeds 5` output is byte-identical across two runs; unknown values are labelled, never zero. Evidence files: cli.r6_analyze_all golden JSON. Feedback to the paper: Report to the research lead which inventory rows (C03-R3, C20-R2, C13-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-006"></a>

## R6-006 - Per-metric validity record

- **Goal**: Every metric carries a validity record: construct, evidence status (checked / literature-only / unchecked), reference used, known failure modes and `diagnostic, not quality`; shown by `analyze --all`, the MCP metrics catalog and the GUI tooltip
- **Paper claims served**: C13-R1 (theme T2, Research instruments in CLI and MCP)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/analysis/metric_validity.cpp, src/analysis/metric_catalog.cpp
- **Preregistered hypothesis and analysis**: Behaviour: the product states per metric what has and has not been validated (C13-R1). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_metric_validity|mcp\.r6_metrics_catalog_validity)"`; 100% of registered metrics have a record; records say `unchecked` where no check exists (no invented status)
- **Data and fixtures**: Registry; X6 and paper validity notes for the 5 checked metrics.
- **Null result**: Behaviour not achieved: Any metric lacks a record or claims checked status without a cited check.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-006 Per-metric validity record. Goal: Every metric carries a validity record: construct, evidence status (checked / literature-only / unchecked), reference used, known failure modes and `diagnostic, not quality`; shown by `analyze --all`, the MCP metrics catalog and the GUI tooltip. Paper claims served (docs/lab/round6/inventory.md rows): C13-R1; theme T2 (Research instruments in CLI and MCP). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/metric_validity.cpp, src/analysis/metric_catalog.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-006-per-metric-validity-record; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-006. Work autonomously and record these documented defaults in Clarifications: Q: Who fills the records? A: Agent from docs/lab and paper sources; unknown means `unchecked`. Q: GUI change? A: Tooltip text only, in the existing evaluation view. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-006. Architecture: mg_core table plus catalog export; Qt only for the tooltip. Files: src/analysis/metric_validity.cpp, src/analysis/metric_catalog.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Registry; X6 and paper validity notes for the 5 checked metrics. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the product states per metric what has and has not been validated (C13-R1).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-006. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-006. Test-first: write the failing tests core.r6_metric_validity, mcp.r6_metrics_catalog_validity before the code, then implement in src/analysis/metric_validity.cpp, src/analysis/metric_catalog.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_metric_validity|mcp\.r6_metrics_catalog_validity)"`, write the evidence files (docs/round6/metric-validity.md generated table), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-006. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-006. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_metric_validity|mcp\.r6_metrics_catalog_validity)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-006. Done when: 100% of registered metrics have a record; records say `unchecked` where no check exists (no invented status). Evidence files: docs/round6/metric-validity.md generated table. Feedback to the paper: Report to the research lead which inventory rows (C13-R1) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-007"></a>

## R6-007 - Adherence instrument in CLI and MCP

- **Goal**: Ship `midigenesis adherence` and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin
- **Paper claims served**: C01-R3, C01-R4, C04-R2, C17-R3 (theme T2, Research instruments in CLI and MCP)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/analysis/structure_adherence.cpp, src/cli/adherence_cli.cpp, src/mcp/evaluation_tools.cpp
- **Preregistered hypothesis and analysis**: Behaviour: a user or agent can ask whether a song meets its plan and brief (C01-R3/R4, C04-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_adherence|cli\.r6_adherence|mcp\.r6_evaluate_adherence)"`; Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses notes, not the declared field
- **Data and fixtures**: Planted variants of R6-004 songs.
- **Null result**: Behaviour not achieved: A planted mismatch passes, or the key check reads only the declared key.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-007 Adherence instrument in CLI and MCP. Goal: Ship `midigenesis adherence` and MCP `evaluate_adherence`: plan vs brief (tempo, metre, key, length, sections), score vs plan per field, realised-key estimate as a separate non-circular check, chord fit per track; per-field pass/fail plus margin. Paper claims served (docs/lab/round6/inventory.md rows): C01-R3, C01-R4, C04-R2, C17-R3; theme T2 (Research instruments in CLI and MCP). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/structure_adherence.cpp, src/cli/adherence_cli.cpp, src/mcp/evaluation_tools.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-007-adherence-instrument-in-cli-and-mcp; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-007. Work autonomously and record these documented defaults in Clarifications: Q: Tolerances? A: Tempo exact, metre exact, key by realised estimate with confidence, length +/- one bar; documented per field. Q: MCP tool budget? A: Adds one read-only tool; still within the role subsets' 20-tool limit. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-007. Architecture: Promotes the test-only promptAdherence/evaluateStructureAdherence to mg_core API; CLI and MCP wrappers. Files: src/analysis/structure_adherence.cpp, src/cli/adherence_cli.cpp, src/mcp/evaluation_tools.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Planted variants of R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: a user or agent can ask whether a song meets its plan and brief (C01-R3/R4, C04-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-007. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-007. Test-first: write the failing tests core.r6_adherence, cli.r6_adherence, mcp.r6_evaluate_adherence before the code, then implement in src/analysis/structure_adherence.cpp, src/cli/adherence_cli.cpp, src/mcp/evaluation_tools.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_adherence|cli\.r6_adherence|mcp\.r6_evaluate_adherence)"`, write the evidence files (cli.r6_adherence golden reports for planted cases), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-007. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-007. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_adherence|cli\.r6_adherence|mcp\.r6_evaluate_adherence)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-007. Done when: Planted mismatches (tempo, key, section count, chord) are each reported on the right field; the realised-key check uses notes, not the declared field. Evidence files: cli.r6_adherence golden reports for planted cases. Feedback to the paper: Report to the research lead which inventory rows (C01-R3, C01-R4, C04-R2, C17-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-008"></a>

## R6-008 - Originality screen as a product command

- **Goal**: Run the near-literal screen from CLI, MCP and GUI export; reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment
- **Paper claims served**: C19-R2, C19-R3 (theme T2, Research instruments in CLI and MCP)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/analysis/originality_screen.cpp, src/cli/screen_cli.cpp, src/mcp/inspection_tools.cpp
- **Preregistered hypothesis and analysis**: Behaviour: the screen is reachable and self-describing (C19-R2, C19-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_screen|mcp\.r6_screen)"`; Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule
- **Data and fixtures**: Independent fixtures only.
- **Null result**: Behaviour not achieved: A report omits threshold or detector, or the source label is lost.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-008 Originality screen as a product command. Goal: Run the near-literal screen from CLI, MCP and GUI export; reports detector name and version, threshold, compared sources with their declared provenance label (stored, not discarded), and states that it is a near-literal screen, not an overlap-risk assessment. Paper claims served (docs/lab/round6/inventory.md rows): C19-R2, C19-R3; theme T2 (Research instruments in CLI and MCP). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/originality_screen.cpp, src/cli/screen_cli.cpp, src/mcp/inspection_tools.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-008-originality-screen-as-a-product-command; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-008. Work autonomously and record these documented defaults in Clarifications: Q: Threshold? A: Keep 0.35 as `uncalibrated` until E04 reports; the report says so. Q: Wording? A: Fixed text: near-literal screen; not a judgement of overlap risk or merit. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-008. Architecture: mg_core screen API with stored provenance label; thin CLI/MCP/GUI wrappers. Files: src/analysis/originality_screen.cpp, src/cli/screen_cli.cpp, src/mcp/inspection_tools.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Independent fixtures only. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the screen is reachable and self-describing (C19-R2, C19-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-008. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-008. Test-first: write the failing tests core.r6_screen, cli.r6_screen, mcp.r6_screen before the code, then implement in src/analysis/originality_screen.cpp, src/cli/screen_cli.cpp, src/mcp/inspection_tools.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_screen|mcp\.r6_screen)"`, write the evidence files (cli.r6_screen golden report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-008. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-008. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_screen|cli\.r6_screen|mcp\.r6_screen)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-008. Done when: Report always contains detector, version, threshold and source labels; identical input yields a hit, transposed input is reported per the documented rule. Evidence files: cli.r6_screen golden report. Feedback to the paper: Report to the research lead which inventory rows (C19-R2, C19-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-009"></a>

## R6-009 - Plan replay and reproduce for MGL songs

- **Goal**: `midigenesis reproduce` covers the MGL path: from a stored plan (including LLM-written plans) re-realise and compare SMF sha256 with the recorded output; `plan.replay` MCP tool (read-only)
- **Paper claims served**: C20-R4, C03-R4 (theme T6, Reproducibility)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-003
- **Files and area**: src/cli/mgl_cli.cpp, src/mgl/replay.cpp
- **Preregistered hypothesis and analysis**: Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(cli\.r6_reproduce_mgl|mcp\.r6_plan_replay)"`; Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track
- **Data and fixtures**: R6-004 MGL songs and stored plans in workspace fixtures.
- **Null result**: Behaviour not achieved: Any stored offline plan fails to reproduce on the build that recorded it.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-009 Plan replay and reproduce for MGL songs. Goal: `midigenesis reproduce` covers the MGL path: from a stored plan (including LLM-written plans) re-realise and compare SMF sha256 with the recorded output; `plan.replay` MCP tool (read-only). Paper claims served (docs/lab/round6/inventory.md rows): C20-R4, C03-R4; theme T6 (Reproducibility). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/cli/mgl_cli.cpp, src/mgl/replay.cpp; predecessors R6-003. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-009-plan-replay-and-reproduce-for-mgl-songs; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-009. Work autonomously and record these documented defaults in Clarifications: Q: Different build? A: Report build mismatch from R6-003 provenance; compare anyway and label. Q: Scope of `recorded`? A: Plan text and output hashes; transcripts stay opt-in and are not needed. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-009. Architecture: Extends the existing reproduce command; mg_core replay API. Files: src/cli/mgl_cli.cpp, src/mgl/replay.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 MGL songs and stored plans in workspace fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the deterministic path from a recorded plan is re-executable (C20-R4).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-009. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-009. Test-first: write the failing tests cli.r6_reproduce_mgl, mcp.r6_plan_replay before the code, then implement in src/cli/mgl_cli.cpp, src/mgl/replay.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(cli\.r6_reproduce_mgl|mcp\.r6_plan_replay)"`, write the evidence files (cli.r6_reproduce_mgl report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-009. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-009. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(cli\.r6_reproduce_mgl|mcp\.r6_plan_replay)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-009. Done when: Re-realising stored MGL plans reproduces recorded SMF hashes on the same build; mismatches are listed per track. Evidence files: cli.r6_reproduce_mgl report. Feedback to the paper: Report to the research lead which inventory rows (C20-R4, C03-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-010"></a>

## R6-010 - Objective-conflict diagnostic, Chebyshev ranking and unknown policy

- **Goal**: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported
- **Paper claims served**: C14-R1, C14-R2, C14-R4 (theme T12, Selection and metric honesty)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/analysis/ranking.cpp, include/midigenesis/analysis/ranking.h
- **Preregistered hypothesis and analysis**: Behaviour: selection states whether its objectives conflict and how unknowns were handled (C14). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"`; Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed
- **Data and fixtures**: Synthetic pools with known structure.
- **Null result**: Behaviour not achieved: Two rankers disagree on unknown handling, or the diagnostic is absent from the report.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-010 Objective-conflict diagnostic, Chebyshev ranking and unknown policy. Goal: Before Pareto ranking report pairwise objective conflict (Kendall tau over the pool) and front size; add Chebyshev scalarisation and a weight sweep as selectable rankers; one documented policy for unknown values used by every ranker, with the missingness rate reported. Paper claims served (docs/lab/round6/inventory.md rows): C14-R1, C14-R2, C14-R4; theme T12 (Selection and metric honesty). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/ranking.cpp, include/midigenesis/analysis/ranking.h; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-010-objective-conflict-diagnostic-chebyshev-ranking; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-010. Work autonomously and record these documented defaults in Clarifications: Q: Which unknown policy? A: Exclude from the objective and count, never impute zero; ranking reports n per objective. Q: Default ranker? A: Unchanged until E11 reports. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-010. Architecture: mg_core only. Files: src/analysis/ranking.cpp, include/midigenesis/analysis/ranking.h. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Synthetic pools with known structure. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: selection states whether its objectives conflict and how unknowns were handled (C14).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-010. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-010. Test-first: write the failing tests core.r6_objective_conflict, core.r6_chebyshev, core.r6_unknown_policy before the code, then implement in src/analysis/ranking.cpp, include/midigenesis/analysis/ranking.h, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)"`, write the evidence files (core test vectors), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-010. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-010. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_objective_conflict|core\.r6_chebyshev|core\.r6_unknown_policy)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-010. Done when: Known pools give expected tau and fronts; all rankers use one unknown policy; missingness rate printed. Evidence files: core test vectors. Feedback to the paper: Report to the research lead which inventory rows (C14-R1, C14-R2, C14-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-011"></a>

## R6-011 - Lab command surface for library-only capabilities

- **Goal**: `midigenesis lab` subcommands for capabilities reachable only from tests: critic ablation, critique loop, QD search, retry runner; each prints a manifest; documented as research commands
- **Paper claims served**: C14-R3 (theme T2, Research instruments in CLI and MCP)
- **Phase, kind, cost, predecessors**: Round 6 research instruments; build; offline; R6-001
- **Files and area**: src/cli/lab_cli.cpp, src/evolution/lab.cpp
- **Preregistered hypothesis and analysis**: Behaviour: library-only capabilities become reachable for experiments (G2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(cli\.r6_lab_commands)"`; Each listed capability runs from the CLI with fixed seeds and produces identical output twice
- **Data and fixtures**: R6-004 fixtures.
- **Null result**: Behaviour not achieved: A capability still needs a test binary to run.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-011 Lab command surface for library-only capabilities. Goal: `midigenesis lab` subcommands for capabilities reachable only from tests: critic ablation, critique loop, QD search, retry runner; each prints a manifest; documented as research commands. Paper claims served (docs/lab/round6/inventory.md rows): C14-R3; theme T2 (Research instruments in CLI and MCP). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/cli/lab_cli.cpp, src/evolution/lab.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-011-lab-command-surface-for-library-only-capabilitie; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-011. Work autonomously and record these documented defaults in Clarifications: Q: Stable interface? A: Marked experimental in help text; not part of the user guide. Q: Provider calls? A: None; offline only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-011. Architecture: Thin CLI over existing mg_core functions. Files: src/cli/lab_cli.cpp, src/evolution/lab.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: library-only capabilities become reachable for experiments (G2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-011. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-011. Test-first: write the failing tests cli.r6_lab_commands before the code, then implement in src/cli/lab_cli.cpp, src/evolution/lab.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(cli\.r6_lab_commands)"`, write the evidence files (cli.r6_lab_commands transcript), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-011. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-011. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(cli\.r6_lab_commands)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-011. Done when: Each listed capability runs from the CLI with fixed seeds and produces identical output twice. Evidence files: cli.r6_lab_commands transcript. Feedback to the paper: Report to the research lead which inventory rows (C14-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-012"></a>

## R6-012 - Recurrence ceilings and guards on campaigns

- **Goal**: Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign
- **Paper claims served**: C17-R2, C13-R3 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-001
- **Files and area**: src/evolution/campaign.cpp, src/evolution/staged_campaign.cpp, src/evolution/melody_guards.cpp
- **Preregistered hypothesis and analysis**: Behaviour: search cannot exceed declared recurrence silently (C17-R2, C13-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards)"`; A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths
- **Data and fixtures**: Seeded campaigns on R6-004 songs.
- **Null result**: Behaviour not achieved: A guarded campaign selects a candidate over the ceiling.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-012 Recurrence ceilings and guards on campaigns. Goal: Implement the recurrence upper bound the plan promises (alarm when exact recurrence exceeds the plan ceiling) and apply the MCP evolution guards to campaign and staged campaign. Paper claims served (docs/lab/round6/inventory.md rows): C17-R2, C13-R3; theme T7 (Plan-field realisation and seams). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/evolution/campaign.cpp, src/evolution/staged_campaign.cpp, src/evolution/melody_guards.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-012-recurrence-ceilings-and-guards-on-campaigns; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-012. Work autonomously and record these documented defaults in Clarifications: Q: Default ceiling? A: From the plan's THEME declaration; none declared means no ceiling and a note. Q: Guard failure action? A: Reject and record; no silent repair. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-012. Architecture: mg_core evolution. Files: src/evolution/campaign.cpp, src/evolution/staged_campaign.cpp, src/evolution/melody_guards.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Seeded campaigns on R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: search cannot exceed declared recurrence silently (C17-R2, C13-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-012. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-012. Test-first: write the failing tests core.r6_recurrence_ceiling, core.r6_campaign_guards before the code, then implement in src/evolution/campaign.cpp, src/evolution/staged_campaign.cpp, src/evolution/melody_guards.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-012. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-012. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_recurrence_ceiling|core\.r6_campaign_guards)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-012. Done when: A campaign that raises exact recurrence past the ceiling is flagged and not selected; guards run on all evolution paths. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C17-R2, C13-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-013"></a>

## R6-013 - TENSION and CADENCE realisation

- **Goal**: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues
- **Paper claims served**: C17-R4, C02-R3 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-001
- **Files and area**: src/mgl/compiler.cpp, src/generators/narrative_energy.cpp, src/generators/phrase_architecture.cpp
- **Preregistered hypothesis and analysis**: Behaviour: declared fields are realised or reported as not realised (C17-R4, C02-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"`; Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged
- **Data and fixtures**: R6-004 MGL songs with TENSION/CADENCE.
- **Null result**: Behaviour not achieved: A declared field is silently ignored.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-013 TENSION and CADENCE realisation. Goal: Realise the TENSION curve (density, register, dynamics) and CADENCE targets at phrase and section ends, or flag the field as declared-not-realised; engines receive position-in-form cues. Paper claims served (docs/lab/round6/inventory.md rows): C17-R4, C02-R3; theme T7 (Plan-field realisation and seams). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/mgl/compiler.cpp, src/generators/narrative_energy.cpp, src/generators/phrase_architecture.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-013-tension-and-cadence-realisation; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-013. Work autonomously and record these documented defaults in Clarifications: Q: Threshold? A: Spearman rho >= 0.7 per song on fixtures, fixed before implementation. Q: Byte identity of old songs? A: Songs without these fields keep their hashes; fixture hash changes are versioned explicitly. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-013. Architecture: mg_core compiler and generators; historical fixture hashes preserved or versioned. Files: src/mgl/compiler.cpp, src/generators/narrative_energy.cpp, src/generators/phrase_architecture.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 MGL songs with TENSION/CADENCE. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: declared fields are realised or reported as not realised (C17-R4, C02-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-013. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-013. Test-first: write the failing tests core.r6_tension_realised, core.r6_cadence_realised before the code, then implement in src/mgl/compiler.cpp, src/generators/narrative_energy.cpp, src/generators/phrase_architecture.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-013. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-013. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_tension_realised|core\.r6_cadence_realised)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-013. Done when: Realised tension curve correlates with the declared curve above the frozen threshold on fixtures; cadence targets are met at declared ends; unrealised fields are flagged. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C17-R4, C02-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-014"></a>

## R6-014 - Boundary-aware engines and seam metrics

- **Goal**: Lead engines use the position-in-form cue to place closing tones at section ends; add seam metrics (pitch jump, density step, harmonic continuity across boundaries) to the registry
- **Paper claims served**: C02-R3, C17-R3 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-013
- **Files and area**: src/generators/melody.cpp, src/generators/transition_generation.cpp, src/analysis/metric_form.cpp
- **Preregistered hypothesis and analysis**: Behaviour: seams become measurable and engines can respond (C02-R3, C17-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_seam_metrics|core\.r6_boundary_engines)"`; Seam metrics computed for all boundaries; boundary-aware mode is opt-in per engine and deterministic
- **Data and fixtures**: R6-004 songs.
- **Null result**: Behaviour not achieved: Seam metrics missing on any boundary.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-014 Boundary-aware engines and seam metrics. Goal: Lead engines use the position-in-form cue to place closing tones at section ends; add seam metrics (pitch jump, density step, harmonic continuity across boundaries) to the registry. Paper claims served (docs/lab/round6/inventory.md rows): C02-R3, C17-R3; theme T7 (Plan-field realisation and seams). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/generators/melody.cpp, src/generators/transition_generation.cpp, src/analysis/metric_form.cpp; predecessors R6-013. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-014-boundary-aware-engines-and-seam-metrics; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-014. Work autonomously and record these documented defaults in Clarifications: Q: Default on? A: Opt-in until E17 reports. Q: Metric validity? A: Recorded as `unchecked` in R6-006. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-014. Architecture: mg_core. Files: src/generators/melody.cpp, src/generators/transition_generation.cpp, src/analysis/metric_form.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: seams become measurable and engines can respond (C02-R3, C17-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-014. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-014. Test-first: write the failing tests core.r6_seam_metrics, core.r6_boundary_engines before the code, then implement in src/generators/melody.cpp, src/generators/transition_generation.cpp, src/analysis/metric_form.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_seam_metrics|core\.r6_boundary_engines)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-014. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-014. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_seam_metrics|core\.r6_boundary_engines)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-014. Done when: Seam metrics computed for all boundaries; boundary-aware mode is opt-in per engine and deterministic. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C02-R3, C17-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-015"></a>

## R6-015 - Parameter integrity: density, energy and integer checks

- **Goal**: Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported
- **Paper claims served**: C03-R2, C16-R1, C16-R3 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-001
- **Files and area**: src/generators/groove_algorithms.cpp, src/generators/percussion_composition.cpp, src/cli/param_parse.cpp
- **Preregistered hypothesis and analysis**: Behaviour: every declared parameter value acts or is reported (C03-R2, C16). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"`; Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass
- **Data and fixtures**: Parameter grid on one fixture song.
- **Null result**: Behaviour not achieved: Any parameter value is silently ignored.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-015 Parameter integrity: density, energy and integer checks. Goal: Reject or round-and-warn fractional values where only integers act (no silent truncation); remove the 0-0.5 drum energy dead zone or document it as a step; expose a velocity parameter; parameter changes that have no effect are reported. Paper claims served (docs/lab/round6/inventory.md rows): C03-R2, C16-R1, C16-R3; theme T7 (Plan-field realisation and seams). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/generators/groove_algorithms.cpp, src/generators/percussion_composition.cpp, src/cli/param_parse.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-015-parameter-integrity-density-energy-and-integer-c; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-015. Work autonomously and record these documented defaults in Clarifications: Q: Error or warning? A: Warning plus rounding, recorded in the manifest; `--strict` makes it an error. Q: Hash changes? A: Versioned fixture hash changes for the energy fix. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-015. Architecture: mg_core generators plus CLI parsing. Files: src/generators/groove_algorithms.cpp, src/generators/percussion_composition.cpp, src/cli/param_parse.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Parameter grid on one fixture song. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: every declared parameter value acts or is reported (C03-R2, C16).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-015. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-015. Test-first: write the failing tests core.r6_energy_response, cli.r6_param_integrity before the code, then implement in src/generators/groove_algorithms.cpp, src/generators/percussion_composition.cpp, src/cli/param_parse.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_energy_response|cli\.r6_param_integrity)"`, write the evidence files (cli.r6_param_integrity transcript), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-015. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-015. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_energy_response|cli\.r6_param_integrity)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-015. Done when: Fractional input yields a warning or error, never silent truncation; energy 0.1 and 0.4 differ; tests pass. Evidence files: cli.r6_param_integrity transcript. Feedback to the paper: Report to the research lead which inventory rows (C03-R2, C16-R1, C16-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-016"></a>

## R6-016 - Development detector

- **Goal**: Detect developed (varied, transposed, re-rhythmed) motif occurrences, not only exact recurrence; report occurrence type
- **Paper claims served**: C02-R2, C15-R2 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-001
- **Files and area**: src/analysis/metric_development.cpp
- **Preregistered hypothesis and analysis**: Behaviour: development becomes detectable (C02-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_development_detector)"`; Planted developments in fixtures are found by type; error rates are left to E04
- **Data and fixtures**: Planted variants from R6-018 transform suite.
- **Null result**: Behaviour not achieved: Planted developments are not found at all.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-016 Development detector. Goal: Detect developed (varied, transposed, re-rhythmed) motif occurrences, not only exact recurrence; report occurrence type. Paper claims served (docs/lab/round6/inventory.md rows): C02-R2, C15-R2; theme T7 (Plan-field realisation and seams). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/metric_development.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-016-development-detector; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-016. Work autonomously and record these documented defaults in Clarifications: Q: Thresholds? A: Fixed in code with a documented default; calibrated by E04. Q: Voices? A: Top voice now; all voices via R6-019. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-016. Architecture: mg_core analysis. Files: src/analysis/metric_development.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Planted variants from R6-018 transform suite. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: development becomes detectable (C02-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-016. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-016. Test-first: write the failing tests core.r6_development_detector before the code, then implement in src/analysis/metric_development.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_development_detector)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-016. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-016. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_development_detector)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-016. Done when: Planted developments in fixtures are found by type; error rates are left to E04. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C02-R2, C15-R2) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-017"></a>

## R6-017 - Brief-constraint re-check gate

- **Goal**: Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, flag it to the person instead of replacing silently
- **Paper claims served**: C06-R2, C06-R4, C12-R4, C01-R3 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 plan fields and seams; build; offline; R6-007
- **Files and area**: src/orchestration/critique_iteration.cpp, src/orchestration/llm_song_plan.cpp
- **Preregistered hypothesis and analysis**: Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict)"`; A revision that breaks a satisfied constraint is refused with the field named; plan-vs-brief tempo conflict raises a visible flag
- **Data and fixtures**: R6-004 briefs with planted conflicts; mock provider replies.
- **Null result**: Behaviour not achieved: A breaking revision commits, or a plan tempo overrides the brief silently.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-017 Brief-constraint re-check gate. Goal: Before committing a revision re-check every previously satisfied brief constraint (tempo, key, length, sections) with the adherence instrument; when an accepted plan's tempo or metre differs from the brief, flag it to the person instead of replacing silently. Paper claims served (docs/lab/round6/inventory.md rows): C06-R2, C06-R4, C12-R4, C01-R3; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/orchestration/critique_iteration.cpp, src/orchestration/llm_song_plan.cpp; predecessors R6-007. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-017-brief-constraint-re-check-gate; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-017. Work autonomously and record these documented defaults in Clarifications: Q: Override? A: The person may accept the plan value explicitly; the choice is recorded. Q: Provider calls? A: None in tests; mock replies. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-017. Architecture: Orchestration layer; no new provider behaviour. Files: src/orchestration/critique_iteration.cpp, src/orchestration/llm_song_plan.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs with planted conflicts; mock provider replies. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: revisions cannot silently undo satisfied constraints (C06-R2) and plan drift is visible (C01-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-017. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-017. Test-first: write the failing tests core.r6_recheck_gate, core.r6_plan_brief_conflict before the code, then implement in src/orchestration/critique_iteration.cpp, src/orchestration/llm_song_plan.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-017. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-017. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_recheck_gate|core\.r6_plan_brief_conflict)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-017. Done when: A revision that breaks a satisfied constraint is refused with the field named; plan-vs-brief tempo conflict raises a visible flag. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C06-R2, C06-R4, C12-R4, C01-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-018"></a>

## R6-018 - Planted-transform suite

- **Goal**: Deterministic transforms with ground-truth labels: transpose, re-rhythm, ornament, inner-voice placement, reharmonise, fragment, augment; each output records what was planted where
- **Paper claims served**: cross-cutting (theme T5, Detector and validator calibration)
- **Phase, kind, cost, predecessors**: Round 6 detector and validator calibration; build; offline; R6-004
- **Files and area**: src/analysis/transform_suite.cpp, tests/r6/transforms/
- **Preregistered hypothesis and analysis**: Behaviour: detectors can be scored against independent labels (G3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)"`; Each transform is deterministic per seed and its label file lists every planted occurrence
- **Data and fixtures**: R6-004 songs.
- **Null result**: Behaviour not achieved: Labels disagree with the transformed notes.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-018 Planted-transform suite. Goal: Deterministic transforms with ground-truth labels: transpose, re-rhythm, ornament, inner-voice placement, reharmonise, fragment, augment; each output records what was planted where. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T5); theme T5 (Detector and validator calibration). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/transform_suite.cpp, tests/r6/transforms/; predecessors R6-004. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-018-planted-transform-suite; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-018. Work autonomously and record these documented defaults in Clarifications: Q: Labels independent? A: Yes, from construction, never from the detector under test. Q: Transform sizes? A: Documented parameter grid frozen in E04. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-018. Architecture: mg_core library plus tool. Files: src/analysis/transform_suite.cpp, tests/r6/transforms/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: detectors can be scored against independent labels (G3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-018. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-018. Test-first: write the failing tests core.r6_transform_suite before the code, then implement in src/analysis/transform_suite.cpp, tests/r6/transforms/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)"`, write the evidence files (tests/r6/transforms/labels/*.json), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-018. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-018. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_transform_suite)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-018. Done when: Each transform is deterministic per seed and its label file lists every planted occurrence. Evidence files: tests/r6/transforms/labels/*.json. Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T5)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-019"></a>

## R6-019 - All-voices fingerprints and inner-voice motif search

- **Goal**: Fingerprint and motif search over all voices, not only the top note; near-duplicate similarity uses the same fingerprints
- **Paper claims served**: C18-R2, C14-R3 (theme T5, Detector and validator calibration)
- **Phase, kind, cost, predecessors**: Round 6 detector and validator calibration; build; offline; R6-016
- **Files and area**: src/analysis/diversity.cpp, src/analysis/motif_search.cpp
- **Preregistered hypothesis and analysis**: Behaviour: detection covers inner voices (C18-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif)"`; Inner-voice planted motifs are found; top-voice results unchanged
- **Data and fixtures**: R6-018 outputs.
- **Null result**: Behaviour not achieved: Inner-voice plants never found.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-019 All-voices fingerprints and inner-voice motif search. Goal: Fingerprint and motif search over all voices, not only the top note; near-duplicate similarity uses the same fingerprints. Paper claims served (docs/lab/round6/inventory.md rows): C18-R2, C14-R3; theme T5 (Detector and validator calibration). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/diversity.cpp, src/analysis/motif_search.cpp; predecessors R6-016. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-019-all-voices-fingerprints-and-inner-voice-motif-se; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-019. Work autonomously and record these documented defaults in Clarifications: Q: Performance budget? A: <= 2x current analysis time on fixtures; measured. Q: Default? A: All voices on; top-only selectable. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-019. Architecture: mg_core. Files: src/analysis/diversity.cpp, src/analysis/motif_search.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-018 outputs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: detection covers inner voices (C18-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-019. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-019. Test-first: write the failing tests core.r6_all_voices_fingerprint, core.r6_inner_voice_motif before the code, then implement in src/analysis/diversity.cpp, src/analysis/motif_search.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-019. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-019. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_all_voices_fingerprint|core\.r6_inner_voice_motif)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-019. Done when: Inner-voice planted motifs are found; top-voice results unchanged. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C18-R2, C14-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-020"></a>

## R6-020 - E04 detector calibration run

- **Goal**: Run E04: score motif finder, development detector, screen and near-duplicate threshold against planted labels
- **Paper claims served**: C15-R2, C18-R2, C19-R2, C14-R3 (theme T5, Detector and validator calibration)
- **Phase, kind, cost, predecessors**: Round 6 detector and validator calibration; experiment; offline; R6-002, R6-018, R6-019, R6-008
- **Files and area**: tests/r6/e04/, docs/round6/results/E-04/
- **Preregistered hypothesis and analysis**: E04: What are the recall and false-positive rates of the motif finder, development detector, originality screen and near-duplicate threshold on planted transforms? Primary metric: Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8). Analysis: Wilson 95% intervals; AUC with bootstrap CI; threshold chosen on calibration split only. Falsifier: Recall below 0.5 for any transform type the paper says is detected.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e04)"`; Registered analysis ran; result recorded (including null or contrary) with manifest
- **Data and fixtures**: R6-018 labelled set.
- **Null result**: E04 null: Rates reported with wide intervals; claim says detection rate unknown beyond literal matches. Contrary: Detector fails on claimed types: claims narrowed to literal recurrence.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-020 E04 detector calibration run. Goal: Run E04: score motif finder, development detector, screen and near-duplicate threshold against planted labels. Paper claims served (docs/lab/round6/inventory.md rows): C15-R2, C18-R2, C19-R2, C14-R3; theme T5 (Detector and validator calibration). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e04/, docs/round6/results/E-04/; predecessors R6-002, R6-018, R6-019, R6-008. Preregistered entry: E04 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-020-e04-detector-calibration-run; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-020. Work autonomously and record these documented defaults in Clarifications: Q: Threshold tuning? A: Not on the test split; calibration and test splits fixed in E04. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-020. Architecture: Experiment via the R6-002 runner. Files: tests/r6/e04/, docs/round6/results/E-04/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-018 labelled set. Experiment design and analysis: E04 design: Planted transforms (R6-018) with labels from construction; negatives = unrelated independent songs. Calibration split (thresholds may be tuned) and test split (frozen) 50/50 by song. Units: Test split of 12 songs x 7 transforms x 4 sizes = 336 positives plus 336 negatives; Wilson half-width about 0.05 at rate 0.8. Primary: Recall at the shipped threshold on the test split, per detector (one primary per detector; detectors reported separately, Holm across detectors for comparisons to 0.8). Secondary: False-positive rate; recall by transform type; ROC AUC; calibrated threshold from the calibration split. Analysis: Wilson 95% intervals; AUC with bootstrap CI; threshold chosen on calibration split only. Stopping: Fixed sets. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-020. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E04 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-020. Test-first: write the failing tests research.r6_e04 before the code, then implement in tests/r6/e04/, docs/round6/results/E-04/, then evidence. Experiment order: freeze check of E04 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e04)"`, write the evidence files (docs/round6/results/E-04/result.md, manifest.json, attempts.jsonl), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-020. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E04 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-020. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e04)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E04`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-020. Done when: Registered analysis ran; result recorded (including null or contrary) with manifest. Evidence files: docs/round6/results/E-04/result.md, manifest.json, attempts.jsonl. Feedback to the paper: E04 support: C15/C18/C19 may state measured recall and FP rates with intervals. Null: Rates reported with wide intervals; claim says detection rate unknown beyond literal matches. Contrary: Detector fails on claimed types: claims narrowed to literal recurrence. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-021"></a>

## R6-021 - E05 validator error-rate study

- **Goal**: Run E05: seeded valid and invalid MGL patches with labels from construction; measure false-pass and false-reject of parse, semantic and lint checks and patch-path visibility
- **Paper claims served**: C05-R2, C05-R3, C01-R2 (theme T5, Detector and validator calibration)
- **Phase, kind, cost, predecessors**: Round 6 detector and validator calibration; experiment; offline; R6-002, R6-004
- **Files and area**: tests/r6/e05/, docs/round6/results/E-05/
- **Preregistered hypothesis and analysis**: E05: How often do parse, semantic and lint checks pass invalid MGL or reject valid MGL, and are malformed patches visible on the patch path? Primary metric: Overall false-pass rate on invalid items. Analysis: Wilson intervals; per-class rates listed without testing. Falsifier: False-pass rate upper Wilson bound above 0.05.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e05)"`; Registered analysis ran; result recorded (including null or contrary) with manifest
- **Data and fixtures**: Generated labelled patch set (frozen).
- **Null result**: E05 null: n/a for estimation; report as measured. Contrary: High false-pass: C05 checking claims narrowed to named classes.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-021 E05 validator error-rate study. Goal: Run E05: seeded valid and invalid MGL patches with labels from construction; measure false-pass and false-reject of parse, semantic and lint checks and patch-path visibility. Paper claims served (docs/lab/round6/inventory.md rows): C05-R2, C05-R3, C01-R2; theme T5 (Detector and validator calibration). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e05/, docs/round6/results/E-05/; predecessors R6-002, R6-004. Preregistered entry: E05 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-021-e05-validator-error-rate-study; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-021. Work autonomously and record these documented defaults in Clarifications: Q: Label source? A: Construction only (seeded edits of known-valid songs). Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-021. Architecture: Experiment via the R6-002 runner. Files: tests/r6/e05/, docs/round6/results/E-05/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Generated labelled patch set (frozen). Experiment design and analysis: E05 design: Seeded edits of known-valid songs: 12 invalid classes and 6 valid-but-unusual classes; labels from construction. Units: 50 items per class (900 total); Wilson half-width <= 0.14 per class, <= 0.03 overall. Primary: Overall false-pass rate on invalid items. Secondary: False-reject rate on valid items; per-class rates; patch-path visibility rate. Analysis: Wilson intervals; per-class rates listed without testing. Stopping: Fixed set. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-021. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E05 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-021. Test-first: write the failing tests research.r6_e05 before the code, then implement in tests/r6/e05/, docs/round6/results/E-05/, then evidence. Experiment order: freeze check of E05 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e05)"`, write the evidence files (docs/round6/results/E-05/result.md, manifest.json), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-021. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E05 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-021. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e05)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E05`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-021. Done when: Registered analysis ran; result recorded (including null or contrary) with manifest. Evidence files: docs/round6/results/E-05/result.md, manifest.json. Feedback to the paper: E05 support: C05 may cite measured validator error rates. Null: n/a for estimation; report as measured. Contrary: High false-pass: C05 checking claims narrowed to named classes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-022"></a>

## R6-022 - E01 cross-compiler and cross-machine determinism

- **Goal**: Run E01: build with CI VS 2022 and local VS 2026 (and /fp:precise vs /fp:fast probe), realise the frozen census, compare SMF sha256
- **Paper claims served**: C20-R1, C03-R4, C20-R3 (theme T6, Reproducibility)
- **Phase, kind, cost, predecessors**: Round 6 reproducibility and persistence; experiment; offline; R6-002, R6-003, R6-009
- **Files and area**: tests/r6/e01/, .github/workflows/r6-determinism.yml, docs/round6/results/E-01/
- **Preregistered hypothesis and analysis**: E01: Is offline realisation byte-identical across MSVC VS 2022 (CI) and VS 2026 (local) builds and two machines, and does /fp mode matter? Primary metric: SMF sha256 identity rate arm 1 vs arm 2. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by engine and first differing event. Falsifier: Any arm 1 vs arm 2 SMF mismatch not attributable to a recorded flag difference.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e01)"`; Registered analysis ran; result recorded with manifest; CI artefact hashes attached
- **Data and fixtures**: Engine fixtures plus R6-004 MGL songs.
- **Null result**: E01 null: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. Contrary: C20-R1 narrows to one build; mismatching engines are named in the paper.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-022 E01 cross-compiler and cross-machine determinism. Goal: Run E01: build with CI VS 2022 and local VS 2026 (and /fp:precise vs /fp:fast probe), realise the frozen census, compare SMF sha256. Paper claims served (docs/lab/round6/inventory.md rows): C20-R1, C03-R4, C20-R3; theme T6 (Reproducibility). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e01/, .github/workflows/r6-determinism.yml, docs/round6/results/E-01/; predecessors R6-002, R6-003, R6-009. Preregistered entry: E01 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-022-e01-cross-compiler-and-cross-machine-determinism; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-022. Work autonomously and record these documented defaults in Clarifications: Q: Second physical machine? A: Optional owner-run arm; CI runner counts as the second machine for the default. Q: Workflow change? A: Adds a manual-dispatch job only; does not alter windows-ci. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-022. Architecture: Experiment; CI job writes hashes as artefacts. Files: tests/r6/e01/, .github/workflows/r6-determinism.yml, docs/round6/results/E-01/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Engine fixtures plus R6-004 MGL songs. Experiment design and analysis: E01 design: Arms: (1) local VS 2026 Release; (2) CI VS 2022 Release; (3) local with /fp:fast probe build (ablation). Baseline: arm 1 run twice (same-build repeat). Units: All engine fixtures plus 24 R6-004 MGL songs x 3 seeds (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Primary: SMF sha256 identity rate arm 1 vs arm 2. Secondary: Identity rate arm 1 vs /fp:fast; metric-value identity (all registry metrics) arm 1 vs 2; per-engine mismatch list. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Mismatches are classified by engine and first differing event. Stopping: Stop after the full census; no early stop. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-022. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E01 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-022. Test-first: write the failing tests research.r6_e01 before the code, then implement in tests/r6/e01/, .github/workflows/r6-determinism.yml, docs/round6/results/E-01/, then evidence. Experiment order: freeze check of E01 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e01)"`, write the evidence files (docs/round6/results/E-01/result.md, hash tables per toolchain), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-022. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E01 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-022. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e01)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E01`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-022. Done when: Registered analysis ran; result recorded with manifest; CI artefact hashes attached. Evidence files: docs/round6/results/E-01/result.md, hash tables per toolchain. Feedback to the paper: E01 support: C20 may say identity holds across the two recorded toolchains and machines (not across all compilers). Null: Not applicable for a census; an incomplete census is reported as incomplete and C20 keeps the one-build wording. Contrary: C20-R1 narrows to one build; mismatching engines are named in the paper. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-023"></a>

## R6-023 - Archive data-only renders and cross-version fixture

- **Goal**: Portable archives include data-only renders (SMF per revision head and a plain JSON note list) so a reader without MidiGenesis gets notes; add a cross-version archive fixture opened by every later build
- **Paper claims served**: C09-R4 (theme T6, Reproducibility)
- **Phase, kind, cost, predecessors**: Round 6 reproducibility and persistence; build; offline; R6-003
- **Files and area**: src/workspace/archive.cpp, src/workspace/archive_container.cpp, tests/fixtures/r6/archive/
- **Preregistered hypothesis and analysis**: Behaviour: archives are readable without MidiGenesis (C09-R4). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)"`; Archive contains SMF and note JSON matching the score; the committed fixture opens and reproduces
- **Data and fixtures**: R6-004 songs.
- **Null result**: Behaviour not achieved: Notes cannot be read without MidiGenesis code.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-023 Archive data-only renders and cross-version fixture. Goal: Portable archives include data-only renders (SMF per revision head and a plain JSON note list) so a reader without MidiGenesis gets notes; add a cross-version archive fixture opened by every later build. Paper claims served (docs/lab/round6/inventory.md rows): C09-R4; theme T6 (Reproducibility). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/workspace/archive.cpp, src/workspace/archive_container.cpp, tests/fixtures/r6/archive/; predecessors R6-003. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-023-archive-data-only-renders-and-cross-version-fixt; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-023. Work autonomously and record these documented defaults in Clarifications: Q: Size cost? A: Measured and reported; renders optional with default on. Q: Transcripts? A: Still excluded by default. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-023. Architecture: mg_core workspace. Files: src/workspace/archive.cpp, src/workspace/archive_container.cpp, tests/fixtures/r6/archive/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: archives are readable without MidiGenesis (C09-R4).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-023. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-023. Test-first: write the failing tests core.r6_archive_data_only, core.r6_archive_cross_version before the code, then implement in src/workspace/archive.cpp, src/workspace/archive_container.cpp, tests/fixtures/r6/archive/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-023. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-023. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_archive_data_only|core\.r6_archive_cross_version)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-023. Done when: Archive contains SMF and note JSON matching the score; the committed fixture opens and reproduces. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C09-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-024"></a>

## R6-024 - E16 re-realisation of recorded LLM plans

- **Goal**: Run E16: re-realise every stored LLM plan (MG-642, P1 pilots, lab stores) and compare with recorded outputs
- **Paper claims served**: C20-R4, C03-R4 (theme T6, Reproducibility)
- **Phase, kind, cost, predecessors**: Round 6 reproducibility and persistence; experiment; offline; R6-002, R6-009
- **Files and area**: tests/r6/e16/, docs/round6/results/E-16/
- **Preregistered hypothesis and analysis**: E16: Do stored LLM-written plans re-realise to their recorded outputs on the recording build? Primary metric: SMF identity rate on the recording build. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Falsifier: Any mismatch on the recording build.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e16)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Stored plans already on disk; no provider call.
- **Null result**: E16 null: n/a. Contrary: Mismatch: C20 narrowed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-024 E16 re-realisation of recorded LLM plans. Goal: Run E16: re-realise every stored LLM plan (MG-642, P1 pilots, lab stores) and compare with recorded outputs. Paper claims served (docs/lab/round6/inventory.md rows): C20-R4, C03-R4; theme T6 (Reproducibility). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e16/, docs/round6/results/E-16/; predecessors R6-002, R6-009. Preregistered entry: E16 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-024-e16-re-realisation-of-recorded-llm-plans; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-024. Work autonomously and record these documented defaults in Clarifications: Q: New provider calls? A: None; only stored plans. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-024. Architecture: Experiment via runner. Files: tests/r6/e16/, docs/round6/results/E-16/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Stored plans already on disk; no provider call. Experiment design and analysis: E16 design: All stored plans; same build vs current build. Units: All stored plans (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Primary: SMF identity rate on the recording build. Secondary: Identity rate on the current build; mismatch classes. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Stopping: Census. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-024. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E16 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-024. Test-first: write the failing tests research.r6_e16 before the code, then implement in tests/r6/e16/, docs/round6/results/E-16/, then evidence. Experiment order: freeze check of E16 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e16)"`, write the evidence files (docs/round6/results/E-16/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-024. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E16 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-024. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e16)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E16`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-024. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-16/result.md. Feedback to the paper: E16 support: C20 may say recorded LLM plans are re-executable offline. Null: n/a. Contrary: Mismatch: C20 narrowed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-025"></a>

## R6-025 - CLI and MCP promote and merge

- **Goal**: Script draft-branch promotion and merge from `midigenesis_ws` and MCP (explicit user action, same checks as the GUI: locks, stale revision refusal, conflict report)
- **Paper claims served**: C09-R3 (theme T14, Persistence measurement)
- **Phase, kind, cost, predecessors**: Round 6 reproducibility and persistence; build; offline; R6-001
- **Files and area**: src/cli_ws/, src/mcp/song_workspace_tools.cpp
- **Preregistered hypothesis and analysis**: Behaviour: persistence experiments can be scripted (C09-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"`; Promote and merge from CLI give the same revisions as the GUI path on fixtures; stale revisions are refused
- **Data and fixtures**: Workspace fixtures.
- **Null result**: Behaviour not achieved: CLI result differs from GUI path.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-025 CLI and MCP promote and merge. Goal: Script draft-branch promotion and merge from `midigenesis_ws` and MCP (explicit user action, same checks as the GUI: locks, stale revision refusal, conflict report). Paper claims served (docs/lab/round6/inventory.md rows): C09-R3; theme T14 (Persistence measurement). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/cli_ws/, src/mcp/song_workspace_tools.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-025-cli-and-mcp-promote-and-merge; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-025. Work autonomously and record these documented defaults in Clarifications: Q: Autonomous promotion? A: No; command requires an explicit flag naming the branch, as user promotion. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-025. Architecture: Workspace service API; no new mutable store. Files: src/cli_ws/, src/mcp/song_workspace_tools.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Workspace fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: persistence experiments can be scripted (C09-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-025. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-025. Test-first: write the failing tests cli.r6_ws_promote_merge, mcp.r6_promote_merge before the code, then implement in src/cli_ws/, src/mcp/song_workspace_tools.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)"`, write the evidence files (cli transcript), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-025. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-025. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(cli\.r6_ws_promote_merge|mcp\.r6_promote_merge)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-025. Done when: Promote and merge from CLI give the same revisions as the GUI path on fixtures; stale revisions are refused. Evidence files: cli transcript. Feedback to the paper: Report to the research lead which inventory rows (C09-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-026"></a>

## R6-026 - E08 kill-and-recover over real histories

- **Goal**: Run E08: kill the workspace process at random points during scripted histories and recover
- **Paper claims served**: C09-R1, C09-R2, C07-R2 (theme T14, Persistence measurement)
- **Phase, kind, cost, predecessors**: Round 6 reproducibility and persistence; experiment; offline; R6-002, R6-025
- **Files and area**: tests/r6/e08/, docs/round6/results/E-08/
- **Preregistered hypothesis and analysis**: E08: After abrupt process termination during scripted histories, are all accepted revisions recovered intact? Primary metric: Accepted-revision loss count. Analysis: Census count with Wilson interval. Falsifier: Any accepted revision lost or corrupted.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e08)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Scripted histories from R6-004 songs.
- **Null result**: E08 null: n/a. Contrary: Loss found: C09 corrected; bug filed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-026 E08 kill-and-recover over real histories. Goal: Run E08: kill the workspace process at random points during scripted histories and recover. Paper claims served (docs/lab/round6/inventory.md rows): C09-R1, C09-R2, C07-R2; theme T14 (Persistence measurement). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e08/, docs/round6/results/E-08/; predecessors R6-002, R6-025. Preregistered entry: E08 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-026-e08-kill-and-recover-over-real-histories; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-026. Work autonomously and record these documented defaults in Clarifications: Q: Power cut? A: Out of scope by default; owner-run optional arm only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-026. Architecture: Experiment via runner. Files: tests/r6/e08/, docs/round6/results/E-08/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Scripted histories from R6-004 songs. Experiment design and analysis: E08 design: Kill points sampled uniformly in time during commit, autosave, promote, merge; recover and verify hashes. Owner-run power-cut arm optional. Units: 400 kills; with 0 losses the Wilson upper bound on loss rate is about 0.01. Primary: Accepted-revision loss count. Secondary: Recovery time; partial-write detection rate. Analysis: Census count with Wilson interval. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-026. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E08 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-026. Test-first: write the failing tests research.r6_e08 before the code, then implement in tests/r6/e08/, docs/round6/results/E-08/, then evidence. Experiment order: freeze check of E08 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e08)"`, write the evidence files (docs/round6/results/E-08/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-026. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E08 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-026. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e08)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E08`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-026. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-08/result.md. Feedback to the paper: E08 support: C09 may cite measured recovery with its interval (process kill, not power loss). Null: n/a. Contrary: Loss found: C09 corrected; bug filed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-027"></a>

## R6-027 - Package export fidelity report

- **Goal**: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles
- **Paper claims served**: C08-R3, C08-R1 (theme T8, Export fidelity)
- **Phase, kind, cost, predecessors**: Round 6 export and edit contracts; build; offline; R6-001
- **Files and area**: src/export/package.cpp, src/midi/smf.cpp
- **Preregistered hypothesis and analysis**: Behaviour: export differences are enumerable (C08). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"`; Planted drop cases each appear in the report; no export silently drops
- **Data and fixtures**: Planted export fixtures.
- **Null result**: Behaviour not achieved: A planted drop is missing from the report.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-027 Package export fidelity report. Goal: Every export lists what it dropped (tempo changes, key changes, within-chord duration differences, duplicate pitches, same-pitch overlaps) in a sidecar report and the UI; structure check runs on bundles. Paper claims served (docs/lab/round6/inventory.md rows): C08-R3, C08-R1; theme T8 (Export fidelity). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/export/package.cpp, src/midi/smf.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-027-package-export-fidelity-report; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-027. Work autonomously and record these documented defaults in Clarifications: Q: Fix drops or report? A: Report all; fix the same-pitch overlap; others listed for later. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-027. Architecture: mg_core export. Files: src/export/package.cpp, src/midi/smf.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Planted export fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: export differences are enumerable (C08).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-027. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-027. Test-first: write the failing tests core.r6_export_drop_report, cli.r6_export_report before the code, then implement in src/export/package.cpp, src/midi/smf.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)"`, write the evidence files (export report goldens), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-027. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-027. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_export_drop_report|cli\.r6_export_report)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-027. Done when: Planted drop cases each appear in the report; no export silently drops. Evidence files: export report goldens. Feedback to the paper: Report to the research lead which inventory rows (C08-R3, C08-R1) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-028"></a>

## R6-028 - E07 MIDI roundtrip and optional third-party reader

- **Goal**: Run E07: export, re-import, compare notes, tempo and metre maps with two comparison methods; optional third-party reader arm only with owner download approval
- **Paper claims served**: C08-R2, C08-R4, C08-R1 (theme T8, Export fidelity)
- **Phase, kind, cost, predecessors**: Round 6 export and edit contracts; experiment; offline; R6-002, R6-027
- **Files and area**: tests/r6/e07/, docs/round6/results/E-07/
- **Preregistered hypothesis and analysis**: E07: Which note, tempo and metre information survives export and re-import, measured by two comparison methods? Primary metric: Fraction of notes round-tripped exactly (SMF). Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Falsifier: Any unreported difference (present in the diff but absent from the drop report).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e07)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 songs and engine fixtures.
- **Null result**: E07 null: n/a (census). Contrary: Unreported differences: C08 narrowed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-028 E07 MIDI roundtrip and optional third-party reader. Goal: Run E07: export, re-import, compare notes, tempo and metre maps with two comparison methods; optional third-party reader arm only with owner download approval. Paper claims served (docs/lab/round6/inventory.md rows): C08-R2, C08-R4, C08-R1; theme T8 (Export fidelity). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e07/, docs/round6/results/E-07/; predecessors R6-002, R6-027. Preregistered entry: E07 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-028-e07-midi-roundtrip-and-optional-third-party-read; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-028. Work autonomously and record these documented defaults in Clarifications: Q: Third-party reader? A: Optional arm, needs owner approval for the download; default result stands without it. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-028. Architecture: Experiment via runner. Files: tests/r6/e07/, docs/round6/results/E-07/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs and engine fixtures. Experiment design and analysis: E07 design: Export SMF and MusicXML, re-import with MidiGenesis; methods: exact event diff and onset/pitch F1. Optional third-party reader arm (owner download approval). Units: All engine fixtures plus R6-004 songs (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Primary: Fraction of notes round-tripped exactly (SMF). Secondary: Tempo and metre map identity; MusicXML note F1; drop-report agreement with R6-027. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Stopping: Census. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-028. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E07 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-028. Test-first: write the failing tests research.r6_e07 before the code, then implement in tests/r6/e07/, docs/round6/results/E-07/, then evidence. Experiment order: freeze check of E07 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e07)"`, write the evidence files (docs/round6/results/E-07/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-028. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E07 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-028. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e07)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E07`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-028. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-07/result.md. Feedback to the paper: E07 support: C08 may say differences are enumerable and listed. Null: n/a (census). Contrary: Unreported differences: C08 narrowed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-029"></a>

## R6-029 - Note-level section locks and declared scope

- **Goal**: Section locks protect notes on every path (whole-score commits, agent proposals); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported
- **Paper claims served**: C07-R3, C07-R4 (theme T11, Edit-contract measurement)
- **Phase, kind, cost, predecessors**: Round 6 export and edit contracts; build; offline; R6-001
- **Files and area**: src/workspace/state.cpp, src/workspace/scope_check.cpp
- **Preregistered hypothesis and analysis**: Behaviour: lock grain is the same on every path (C07-R3/R4). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"`; A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass
- **Data and fixtures**: Workspace fixtures with locks.
- **Null result**: Behaviour not achieved: Any path changes locked notes.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-029 Note-level section locks and declared scope. Goal: Section locks protect notes on every path (whole-score commits, agent proposals); commits declare their scope and are refused when notes outside it change; dropped clashing notes are reported. Paper claims served (docs/lab/round6/inventory.md rows): C07-R3, C07-R4; theme T11 (Edit-contract measurement). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/workspace/state.cpp, src/workspace/scope_check.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-029-note-level-section-locks-and-declared-scope; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-029. Work autonomously and record these documented defaults in Clarifications: Q: Old projects? A: Lock metadata reinterpreted; no migration of notes. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-029. Architecture: Workspace service. Files: src/workspace/state.cpp, src/workspace/scope_check.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Workspace fixtures with locks. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: lock grain is the same on every path (C07-R3/R4).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-029. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-029. Test-first: write the failing tests core.r6_section_lock_notes, core.r6_declared_scope before the code, then implement in src/workspace/state.cpp, src/workspace/scope_check.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-029. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-029. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-029. Done when: A whole-score commit changing a locked section's notes is refused; out-of-scope changes refused; tests pass. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C07-R3, C07-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-030"></a>

## R6-030 - Semantic merge check

- **Goal**: Beyond spatial overlap, flag merges that create register collisions, parallel fifths between merged parts, or chord-fit drops; advisory with explicit accept
- **Paper claims served**: C04-R4, C07-R1 (theme T11, Edit-contract measurement)
- **Phase, kind, cost, predecessors**: Round 6 export and edit contracts; build; offline; R6-029
- **Files and area**: src/workspace/merge_semantic.cpp
- **Preregistered hypothesis and analysis**: Behaviour: merges report musical clashes (C04-R4). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_semantic_merge)"`; Planted semantic clashes flagged; clean merges pass
- **Data and fixtures**: Planted merge fixtures.
- **Null result**: Behaviour not achieved: Planted clash not flagged.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-030 Semantic merge check. Goal: Beyond spatial overlap, flag merges that create register collisions, parallel fifths between merged parts, or chord-fit drops; advisory with explicit accept. Paper claims served (docs/lab/round6/inventory.md rows): C04-R4, C07-R1; theme T11 (Edit-contract measurement). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/workspace/merge_semantic.cpp; predecessors R6-029. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-030-semantic-merge-check; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-030. Work autonomously and record these documented defaults in Clarifications: Q: Blocking? A: Advisory; the person accepts explicitly. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-030. Architecture: Workspace service using mg_core metrics. Files: src/workspace/merge_semantic.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Planted merge fixtures. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: merges report musical clashes (C04-R4).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-030. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-030. Test-first: write the failing tests core.r6_semantic_merge before the code, then implement in src/workspace/merge_semantic.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_semantic_merge)"`, write the evidence files (core test report), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-030. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-030. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_semantic_merge)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-030. Done when: Planted semantic clashes flagged; clean merges pass. Evidence files: core test report. Feedback to the paper: Report to the research lead which inventory rows (C04-R4, C07-R1) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-031"></a>

## R6-031 - E06 X4b edit-contract experiment

- **Goal**: Run E06: disjoint and overlapping proposals from several principals; count false refusals and lost accepted changes
- **Paper claims served**: C07-R1, C04-R4 (theme T11, Edit-contract measurement)
- **Phase, kind, cost, predecessors**: Round 6 export and edit contracts; experiment; offline; R6-002, R6-029, R6-030
- **Files and area**: tests/r6/e06/, docs/round6/results/E-06/
- **Preregistered hypothesis and analysis**: E06: Do disjoint proposals from several principals commit without false refusal, and is no accepted change lost? Primary metric: False-refusal rate for disjoint proposals. Analysis: Wilson intervals; lost changes as census. Falsifier: Any lost accepted change, or false-refusal upper bound above 0.1.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e06)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Scripted proposals on R6-004 songs.
- **Null result**: E06 null: Report rates; claim unchanged. Contrary: Lost change found: C07 corrected and a bug filed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-031 E06 X4b edit-contract experiment. Goal: Run E06: disjoint and overlapping proposals from several principals; count false refusals and lost accepted changes. Paper claims served (docs/lab/round6/inventory.md rows): C07-R1, C04-R4; theme T11 (Edit-contract measurement). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e06/, docs/round6/results/E-06/; predecessors R6-002, R6-029, R6-030. Preregistered entry: E06 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-031-e06-x4b-edit-contract-experiment; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-031. Work autonomously and record these documented defaults in Clarifications: Q: Principals? A: Scripted CLI and MCP clients; no providers. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-031. Architecture: Experiment via runner. Files: tests/r6/e06/, docs/round6/results/E-06/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Scripted proposals on R6-004 songs. Experiment design and analysis: E06 design: Scripted CLI and MCP principals; disjoint, adjacent and overlapping proposals; locks on and off; semantic merge check on (R6-030). Units: 300 proposal pairs per condition; lost-change census. Primary: False-refusal rate for disjoint proposals. Secondary: Lost accepted changes (census, expected 0); semantic flags per merge; stale refusals. Analysis: Wilson intervals; lost changes as census. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-031. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E06 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-031. Test-first: write the failing tests research.r6_e06 before the code, then implement in tests/r6/e06/, docs/round6/results/E-06/, then evidence. Experiment order: freeze check of E06 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e06)"`, write the evidence files (docs/round6/results/E-06/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-031. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E06 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-031. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e06)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E06`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-031. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-06/result.md. Feedback to the paper: E06 support: C07 may report measured refusal cost. Null: Report rates; claim unchanged. Contrary: Lost change found: C07 corrected and a bug filed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-032"></a>

## R6-032 - Mock LLM provider for dry runs

- **Goal**: Deterministic scripted provider for experiment dry runs: replays recorded or authored replies, simulates refusals, malformed output, latency and cost; never counts as a real model and is labelled in every manifest
- **Paper claims served**: cross-cutting (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); build; offline; R6-001
- **Files and area**: src/ai/mock_provider.cpp, tests/r6/mock_llm/
- **Preregistered hypothesis and analysis**: Behaviour: every provider experiment can be dry-run offline. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_mock_provider)"`; Dry runs of every capped arm complete at 0 USD with label `mock`; mock results are never reported as model results
- **Data and fixtures**: Authored reply scripts.
- **Null result**: Behaviour not achieved: A mock result is reported without the mock label.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-032 Mock LLM provider for dry runs. Goal: Deterministic scripted provider for experiment dry runs: replays recorded or authored replies, simulates refusals, malformed output, latency and cost; never counts as a real model and is labelled in every manifest. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T4); theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/ai/mock_provider.cpp, tests/r6/mock_llm/; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-032-mock-llm-provider-for-dry-runs; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-032. Work autonomously and record these documented defaults in Clarifications: Q: Network? A: None; in-process. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-032. Architecture: src/ai provider factory registration. Files: src/ai/mock_provider.cpp, tests/r6/mock_llm/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Authored reply scripts. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: every provider experiment can be dry-run offline.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-032. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-032. Test-first: write the failing tests core.r6_mock_provider before the code, then implement in src/ai/mock_provider.cpp, tests/r6/mock_llm/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_mock_provider)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-032. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-032. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_mock_provider)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-032. Done when: Dry runs of every capped arm complete at 0 USD with label `mock`; mock results are never reported as model results. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T4)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-033"></a>

## R6-033 - E14 mocked provider fault grid

- **Goal**: Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider
- **Paper claims served**: C12-R3, C11-R4 (theme T9, Telemetry and budget)
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; offline; R6-002, R6-032
- **Files and area**: tests/r6/e14/, docs/round6/results/E-14/
- **Preregistered hypothesis and analysis**: E14: For each fault type and retry policy, does the product end in the documented state, without silent switch or automatic resend of uncertain requests? Primary metric: Fraction of cells ending in the documented terminal state. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Falsifier: Any silent switch, automatic resend of an uncertain request, or undocumented terminal state.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e14)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Mock fault scripts.
- **Null result**: E14 null: n/a. Contrary: Deviation found: C12 corrected; bug filed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-033 E14 mocked provider fault grid. Goal: Run E14: fault types (timeout, 429, 5xx, malformed, refusal, truncated stream, uncertain delivery) x retry policy on the mock provider. Paper claims served (docs/lab/round6/inventory.md rows): C12-R3, C11-R4; theme T9 (Telemetry and budget). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e14/, docs/round6/results/E-14/; predecessors R6-002, R6-032. Preregistered entry: E14 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-033-e14-mocked-provider-fault-grid; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-033. Work autonomously and record these documented defaults in Clarifications: Q: Real providers? A: No; the grid is mock only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-033. Architecture: Experiment via runner. Files: tests/r6/e14/, docs/round6/results/E-14/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock fault scripts. Experiment design and analysis: E14 design: 7 fault types x 3 policies on the mock provider; deterministic. Units: 21 cells x 10 repeats (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Primary: Fraction of cells ending in the documented terminal state. Secondary: Silent switches (expected 0); automatic resends of uncertain requests (expected 0); budget left reserved. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Stopping: Census. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-033. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E14 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-033. Test-first: write the failing tests research.r6_e14 before the code, then implement in tests/r6/e14/, docs/round6/results/E-14/, then evidence. Experiment order: freeze check of E14 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e14)"`, write the evidence files (docs/round6/results/E-14/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-033. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E14 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-033. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e14)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E14`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-033. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-14/result.md. Feedback to the paper: E14 support: C12 may cite the fault grid as passed. Null: n/a. Contrary: Deviation found: C12 corrected; bug filed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-034"></a>

## R6-034 - Single-agent arm

- **Goal**: One agent with the same partition, tools and budget as the role team, for matched comparisons
- **Paper claims served**: C04-R1, C04-R3 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); build; offline; R6-032
- **Files and area**: src/orchestration/single_agent_arm.cpp
- **Preregistered hypothesis and analysis**: Behaviour: an RQ04 comparison arm exists. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_single_agent_arm)"`; Mock dry run produces a complete song with the same budget accounting as the role arm
- **Data and fixtures**: Mock replies.
- **Null result**: Behaviour not achieved: Arm cannot run at matched budget.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-034 Single-agent arm. Goal: One agent with the same partition, tools and budget as the role team, for matched comparisons. Paper claims served (docs/lab/round6/inventory.md rows): C04-R1, C04-R3; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/orchestration/single_agent_arm.cpp; predecessors R6-032. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-034-single-agent-arm; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-034. Work autonomously and record these documented defaults in Clarifications: Q: Same tools? A: Union of the role subsets, capped at 20 tools. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-034. Architecture: Orchestration. Files: src/orchestration/single_agent_arm.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock replies. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: an RQ04 comparison arm exists.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-034. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-034. Test-first: write the failing tests core.r6_single_agent_arm before the code, then implement in src/orchestration/single_agent_arm.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_single_agent_arm)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-034. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-034. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_single_agent_arm)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-034. Done when: Mock dry run produces a complete song with the same budget accounting as the role arm. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C04-R1, C04-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-035"></a>

## R6-035 - Direct-notes and checked-LLM arms

- **Goal**: Arm B: the LLM writes notes directly (MGL NOTE patches) from the brief; arm C: B plus the same lint, verifiers and best-of-k at matched calls; refusals and malformed outputs counted per attempt
- **Paper claims served**: C01-R1, C03-R1, C01-R2 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); build; offline; R6-032
- **Files and area**: src/orchestration/direct_notes_arm.cpp
- **Preregistered hypothesis and analysis**: Behaviour: RQ01 arms exist. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_direct_notes_arm|core\.r6_checked_llm_arm)"`; Both arms dry-run on the mock provider with matched call budgets; attempt records complete
- **Data and fixtures**: Mock replies.
- **Null result**: Behaviour not achieved: Arms cannot match calls.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-035 Direct-notes and checked-LLM arms. Goal: Arm B: the LLM writes notes directly (MGL NOTE patches) from the brief; arm C: B plus the same lint, verifiers and best-of-k at matched calls; refusals and malformed outputs counted per attempt. Paper claims served (docs/lab/round6/inventory.md rows): C01-R1, C03-R1, C01-R2; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/orchestration/direct_notes_arm.cpp; predecessors R6-032. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-035-direct-notes-and-checked-llm-arms; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-035. Work autonomously and record these documented defaults in Clarifications: Q: k? A: Matched to plan arm call count, recorded in the manifest. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-035. Architecture: Orchestration. Files: src/orchestration/direct_notes_arm.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock replies. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: RQ01 arms exist.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-035. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-035. Test-first: write the failing tests core.r6_direct_notes_arm, core.r6_checked_llm_arm before the code, then implement in src/orchestration/direct_notes_arm.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_direct_notes_arm|core\.r6_checked_llm_arm)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-035. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-035. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_direct_notes_arm|core\.r6_checked_llm_arm)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-035. Done when: Both arms dry-run on the mock provider with matched call budgets; attempt records complete. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C01-R1, C03-R1, C01-R2) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-036"></a>

## R6-036 - Seeded-fault diagnosis harness

- **Goal**: Songs with seeded musical faults (labelled), three arms: no tools, precomputed facts, tool calls; scores localisation and classification; classifies tool-trace failures
- **Paper claims served**: C05-R1, C05-R4 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); build; offline; R6-032, R6-018
- **Files and area**: src/orchestration/diagnosis_harness.cpp, tests/r6/faults/
- **Preregistered hypothesis and analysis**: Behaviour: RQ05 can run. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_diagnosis_harness)"`; Mock dry run scores a known answer key exactly
- **Data and fixtures**: Seeded faults from R6-018.
- **Null result**: Behaviour not achieved: Scoring disagrees with the key.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-036 Seeded-fault diagnosis harness. Goal: Songs with seeded musical faults (labelled), three arms: no tools, precomputed facts, tool calls; scores localisation and classification; classifies tool-trace failures. Paper claims served (docs/lab/round6/inventory.md rows): C05-R1, C05-R4; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/orchestration/diagnosis_harness.cpp, tests/r6/faults/; predecessors R6-032, R6-018. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-036-seeded-fault-diagnosis-harness; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-036. Work autonomously and record these documented defaults in Clarifications: Q: Fault classes? A: Frozen list in E20. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-036. Architecture: Orchestration plus fixtures. Files: src/orchestration/diagnosis_harness.cpp, tests/r6/faults/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Seeded faults from R6-018. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: RQ05 can run.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-036. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-036. Test-first: write the failing tests core.r6_diagnosis_harness before the code, then implement in src/orchestration/diagnosis_harness.cpp, tests/r6/faults/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_diagnosis_harness)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-036. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-036. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_diagnosis_harness)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-036. Done when: Mock dry run scores a known answer key exactly. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C05-R1, C05-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-037"></a>

## R6-037 - Repair, resample and self-critique arms

- **Goal**: Three revision strategies at matched budget with a configurable round limit; per-round constraint satisfaction recorded
- **Paper claims served**: C06-R1, C06-R3, C06-R4, C02-R4 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); build; offline; R6-032, R6-017
- **Files and area**: src/orchestration/revision_arms.cpp
- **Preregistered hypothesis and analysis**: Behaviour: C06 comparisons can run. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)"`; Mock dry run records per-round curves for all three arms
- **Data and fixtures**: Mock replies.
- **Null result**: Behaviour not achieved: Arms not budget-matched.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-037 Repair, resample and self-critique arms. Goal: Three revision strategies at matched budget with a configurable round limit; per-round constraint satisfaction recorded. Paper claims served (docs/lab/round6/inventory.md rows): C06-R1, C06-R3, C06-R4, C02-R4; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/orchestration/revision_arms.cpp; predecessors R6-032, R6-017. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-037-repair-resample-and-self-critique-arms; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-037. Work autonomously and record these documented defaults in Clarifications: Q: Round limit? A: 1..4, recorded. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-037. Architecture: Orchestration. Files: src/orchestration/revision_arms.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock replies. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: C06 comparisons can run.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-037. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-037. Test-first: write the failing tests core.r6_revision_arms before the code, then implement in src/orchestration/revision_arms.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-037. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-037. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_revision_arms)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-037. Done when: Mock dry run records per-round curves for all three arms. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C06-R1, C06-R3, C06-R4, C02-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-038"></a>

## R6-038 - E18 RQ01 plan vs direct notes vs checked LLM (capped)

- **Goal**: Run E18 mock arm, then the paid arm only under a new owner cap
- **Paper claims served**: C01-R1, C03-R1, C01-R2, C01-R3 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; capped; R6-002, R6-035, R6-007
- **Files and area**: tests/r6/e18/, docs/round6/results/E-18/
- **Preregistered hypothesis and analysis**: E18: On the same briefs, does an LLM writing an MGL plan compiled by engines meet stacked explicit constraints more often than the LLM writing notes directly, and than direct notes plus the same checks and best-of-k at matched calls? Primary metric: Brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C. Analysis: Exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm. Falsifier: A does not beat C (p >= 0.05 or C higher).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e18_mock)"`; Mock arm passes; paid arm result recorded with manifest when the cap exists
- **Data and fixtures**: R6-004 briefs.
- **Null result**: E18 null: C01 states plan vs checked direct generation is not distinguished at this n. Contrary: C beats A: C01 revised to credit checking, not the plan.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-038 E18 RQ01 plan vs direct notes vs checked LLM (capped). Goal: Run E18 mock arm, then the paid arm only under a new owner cap. Paper claims served (docs/lab/round6/inventory.md rows): C01-R1, C03-R1, C01-R2, C01-R3; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e18/, docs/round6/results/E-18/; predecessors R6-002, R6-035, R6-007. Preregistered entry: E18 in docs/round6/experiments-r6.md (frozen). Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-038-e18-rq01-plan-vs-direct-notes-vs-checked-llm-cap; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-038. Work autonomously and record these documented defaults in Clarifications: Q: Models? A: Pinned model ids (R6-044) recorded; no silent switch. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; mock arm only until the owner decision. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-038. Architecture: Experiment via runner. Files: tests/r6/e18/, docs/round6/results/E-18/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs. Experiment design and analysis: E18 design: Arms: A plan+compile; B direct notes; C B plus lint, verifiers and best-of-k (matched calls). Baseline: offline parser plan from the same brief. Units: 24 briefs x 2 providers (Claude pinned; Qwen local if approved) x 3 replicates; unit = brief. McNemar on brief-level all-constraints-met: with discordance 30% and true effect 20 points, n=24 x 3 gives about 0.7 power; precision stated as Wilson intervals; this is reported as a pilot-scale confirmatory test. Primary: Brief-level stacked-constraint satisfaction (all R6-007 fields pass), A vs C. Secondary: A vs B; malformed/refusal rate per arm; plan-vs-brief field agreement vs offline parser; cost per satisfied brief. Analysis: Exact McNemar A vs C (primary), Holm for secondaries; Wilson intervals per arm. Stopping: Fixed n, or the owner cap reached: partial results reported with n achieved. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-038. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E18 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-038. Test-first: write the failing tests research.r6_e18_mock before the code, then implement in tests/r6/e18/, docs/round6/results/E-18/, then evidence. Experiment order: freeze check of E18 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e18_mock)"`, write the evidence files (docs/round6/results/E-18/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-038. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E18 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-038. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e18_mock)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E18`; mock arm only until the owner decision is recorded; never start a paid or local-model run without it. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-038. Done when: Mock arm passes; paid arm result recorded with manifest when the cap exists. Evidence files: docs/round6/results/E-18/result.md. Feedback to the paper: E18 support: C01 may say the plan layer adds adherence beyond checking, for these providers. Null: C01 states plan vs checked direct generation is not distinguished at this n. Contrary: C beats A: C01 revised to credit checking, not the plan. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-039"></a>

## R6-039 - E19 RQ04 roles vs single agent (capped)

- **Goal**: Run E19 mock arm, then the paid arm under a new owner cap
- **Paper claims served**: C04-R1, C04-R3 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; capped; R6-002, R6-034
- **Files and area**: tests/r6/e19/, docs/round6/results/E-19/
- **Preregistered hypothesis and analysis**: E19: At matched token budget, do specialised roles produce higher plan adherence than one agent with the same tools? Primary metric: Brief-level adherence pass (R6-007), roles vs single. Analysis: Exact McNemar; Holm for secondaries. Falsifier: Roles not better (p >= 0.05).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e19_mock)"`; Mock arm passes; paid result recorded with manifest when the cap exists
- **Data and fixtures**: R6-004 briefs.
- **Null result**: E19 null: C04 says no difference detected at this n. Contrary: Single agent better: C04 revised.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-039 E19 RQ04 roles vs single agent (capped). Goal: Run E19 mock arm, then the paid arm under a new owner cap. Paper claims served (docs/lab/round6/inventory.md rows): C04-R1, C04-R3; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e19/, docs/round6/results/E-19/; predecessors R6-002, R6-034. Preregistered entry: E19 in docs/round6/experiments-r6.md (frozen). Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-039-e19-rq04-roles-vs-single-agent-capped; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-039. Work autonomously and record these documented defaults in Clarifications: Q: Budget matching? A: Equal token budget per song, recorded. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; mock arm only until the owner decision. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-039. Architecture: Experiment via runner. Files: tests/r6/e19/, docs/round6/results/E-19/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs. Experiment design and analysis: E19 design: Arms: role team vs single agent (R6-034); same partition, tools, budget. Units: 24 briefs x 1 provider x 2 replicates; paired by brief; power about 0.6 for 20-point difference (pilot scale, stated). Primary: Brief-level adherence pass (R6-007), roles vs single. Secondary: Cost; critic flags; role-plan adherence per track. Analysis: Exact McNemar; Holm for secondaries. Stopping: Fixed n or cap reached. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-039. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E19 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-039. Test-first: write the failing tests research.r6_e19_mock before the code, then implement in tests/r6/e19/, docs/round6/results/E-19/, then evidence. Experiment order: freeze check of E19 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e19_mock)"`, write the evidence files (docs/round6/results/E-19/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-039. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E19 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-039. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e19_mock)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E19`; mock arm only until the owner decision is recorded; never start a paid or local-model run without it. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-039. Done when: Mock arm passes; paid result recorded with manifest when the cap exists. Evidence files: docs/round6/results/E-19/result.md. Feedback to the paper: E19 support: C04 may say roles add adherence at matched budget. Null: C04 says no difference detected at this n. Contrary: Single agent better: C04 revised. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-040"></a>

## R6-040 - E20 RQ05 seeded-fault diagnosis (capped)

- **Goal**: Run E20 mock arm, then the paid arm under a new owner cap
- **Paper claims served**: C05-R1, C05-R4 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; capped; R6-002, R6-036
- **Files and area**: tests/r6/e20/, docs/round6/results/E-20/
- **Preregistered hypothesis and analysis**: E20: Do tool calls or precomputed facts improve an LLM's localisation of seeded musical faults over no tools? Primary metric: Correct localisation rate, tool calls vs no tools. Analysis: Cochran Q then exact McNemar pairs with Holm. Falsifier: Tool calls not better than no tools.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e20_mock)"`; Mock arm passes; paid result recorded with manifest when the cap exists
- **Data and fixtures**: R6-036 fault set.
- **Null result**: E20 null: C05 says not shown. Contrary: No tools better: reported.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-040 E20 RQ05 seeded-fault diagnosis (capped). Goal: Run E20 mock arm, then the paid arm under a new owner cap. Paper claims served (docs/lab/round6/inventory.md rows): C05-R1, C05-R4; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e20/, docs/round6/results/E-20/; predecessors R6-002, R6-036. Preregistered entry: E20 in docs/round6/experiments-r6.md (frozen). Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-040-e20-rq05-seeded-fault-diagnosis-capped; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-040. Work autonomously and record these documented defaults in Clarifications: Q: Tools? A: Read and analyze tools only, <= 20, propose-only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; mock arm only until the owner decision. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-040. Architecture: Experiment via runner. Files: tests/r6/e20/, docs/round6/results/E-20/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-036 fault set. Experiment design and analysis: E20 design: Arms: no tools; precomputed facts; tool calls. Labelled seeded faults (R6-036). Units: 60 faulted songs x 3 arms; paired by song; precision Wilson half-width about 0.12. Primary: Correct localisation rate, tool calls vs no tools. Secondary: Facts vs no tools; classification accuracy; tool-trace failure classes. Analysis: Cochran Q then exact McNemar pairs with Holm. Stopping: Fixed n or cap reached. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-040. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E20 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-040. Test-first: write the failing tests research.r6_e20_mock before the code, then implement in tests/r6/e20/, docs/round6/results/E-20/, then evidence. Experiment order: freeze check of E20 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e20_mock)"`, write the evidence files (docs/round6/results/E-20/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-040. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E20 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-040. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e20_mock)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E20`; mock arm only until the owner decision is recorded; never start a paid or local-model run without it. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-040. Done when: Mock arm passes; paid result recorded with manifest when the cap exists. Evidence files: docs/round6/results/E-20/result.md. Feedback to the paper: E20 support: C05 may say tools improve diagnosis. Null: C05 says not shown. Contrary: No tools better: reported. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-041"></a>

## R6-041 - E21 repair vs resample vs self-critique (capped)

- **Goal**: Run E21 mock arm, then the paid arm under a new owner cap
- **Paper claims served**: C06-R1, C06-R3, C02-R4 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; capped; R6-002, R6-037
- **Files and area**: tests/r6/e21/, docs/round6/results/E-21/
- **Preregistered hypothesis and analysis**: E21: When a constraint fails, does located repair restore it more often than resampling or self-critique at matched budget, and how does it change with rounds? Primary metric: Constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample. Analysis: Exact McNemar; Holm across secondaries; curves descriptive. Falsifier: Repair not better than resample.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e21_mock)"`; Mock arm passes; paid result recorded with manifest when the cap exists
- **Data and fixtures**: R6-004 briefs with failed constraints.
- **Null result**: E21 null: C06 says not shown. Contrary: Resample better: C06 revised.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-041 E21 repair vs resample vs self-critique (capped). Goal: Run E21 mock arm, then the paid arm under a new owner cap. Paper claims served (docs/lab/round6/inventory.md rows): C06-R1, C06-R3, C02-R4; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e21/, docs/round6/results/E-21/; predecessors R6-002, R6-037. Preregistered entry: E21 in docs/round6/experiments-r6.md (frozen). Owner gate: Owner decision: a new spend cap for this experiment (the remaining Round 5 cap is not reused); the mock arm (0 USD) runs without it. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-041-e21-repair-vs-resample-vs-self-critique-capped; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-041. Work autonomously and record these documented defaults in Clarifications: Q: Constraint families? A: Tempo/metre, key, length/sections, chord fit. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; mock arm only until the owner decision. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-041. Architecture: Experiment via runner. Files: tests/r6/e21/, docs/round6/results/E-21/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs with failed constraints. Experiment design and analysis: E21 design: Arms: located repair; resample; self-critique; rounds 1..4 recorded. Units: 48 failed-constraint cases x 3 arms; paired by case. Primary: Constraint restored without breaking others (R6-017 re-check) by round 2, repair vs resample. Secondary: Per-round curves; self-critique vs repair; cost. Analysis: Exact McNemar; Holm across secondaries; curves descriptive. Stopping: Fixed n or cap reached. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-041. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E21 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-041. Test-first: write the failing tests research.r6_e21_mock before the code, then implement in tests/r6/e21/, docs/round6/results/E-21/, then evidence. Experiment order: freeze check of E21 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e21_mock)"`, write the evidence files (docs/round6/results/E-21/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-041. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E21 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-041. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e21_mock)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E21`; mock arm only until the owner decision is recorded; never start a paid or local-model run without it. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-041. Done when: Mock arm passes; paid result recorded with manifest when the cap exists. Evidence files: docs/round6/results/E-21/result.md. Feedback to the paper: E21 support: C06 may cite located repair benefit. Null: C06 says not shown. Contrary: Resample better: C06 revised. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-042"></a>

## R6-042 - E22 local Qwen configuration spread

- **Goal**: Run E22 mock arm, then the local Qwen arm with owner LM Studio approval
- **Paper claims served**: C11-R1 (theme T4, Realiser and agent comparisons (mock first, capped))
- **Phase, kind, cost, predecessors**: Round 6 provider arms (mock first, capped); experiment; local-model; R6-002, R6-043
- **Files and area**: tests/r6/e22/, docs/round6/results/E-22/
- **Preregistered hypothesis and analysis**: E22: How much do adherence and refusal rates vary across prompt wordings and repeated runs for one local configuration? Primary metric: Range (max minus min) of brief-level adherence pass rate across wordings. Analysis: Descriptive with bootstrap CI over briefs. Falsifier: Spread > 0.2 (single-wording results not representative).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e22_mock)"`; Mock arm passes; local result recorded with manifest when approved
- **Data and fixtures**: R6-004 briefs.
- **Null result**: E22 null: Spread small: single-wording comparisons allowed with caveat. Contrary: Large spread: paper requires multiple wordings.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Owner gate: Owner decision: LM Studio approval for each local Qwen run; the mock arm runs without it.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-042 E22 local Qwen configuration spread. Goal: Run E22 mock arm, then the local Qwen arm with owner LM Studio approval. Paper claims served (docs/lab/round6/inventory.md rows): C11-R1; theme T4 (Realiser and agent comparisons (mock first, capped)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e22/, docs/round6/results/E-22/; predecessors R6-002, R6-043. Preregistered entry: E22 in docs/round6/experiments-r6.md (frozen). Owner gate: Owner decision: LM Studio approval for each local Qwen run; the mock arm runs without it. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-042-e22-local-qwen-configuration-spread; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-042. Work autonomously and record these documented defaults in Clarifications: Q: Which model? A: Owner's qwen/qwen3.8-27b as tested example; quantisation and runtime recorded. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; mock arm only until the owner decision. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-042. Architecture: Experiment via runner. Files: tests/r6/e22/, docs/round6/results/E-22/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs. Experiment design and analysis: E22 design: One local Qwen configuration; 3 prompt wordings; 5 repeats; recorded runtime and quantisation. Units: 24 briefs x 3 wordings x 5 repeats; descriptive spread. Primary: Range (max minus min) of brief-level adherence pass rate across wordings. Secondary: Refusal rate spread; latency distribution. Analysis: Descriptive with bootstrap CI over briefs. Stopping: Fixed n or owner stop. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-042. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E22 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-042. Test-first: write the failing tests research.r6_e22_mock before the code, then implement in tests/r6/e22/, docs/round6/results/E-22/, then evidence. Experiment order: freeze check of E22 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e22_mock)"`, write the evidence files (docs/round6/results/E-22/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-042. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E22 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-042. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e22_mock)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E22`; mock arm only until the owner decision is recorded; never start a paid or local-model run without it. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-042. Done when: Mock arm passes; local result recorded with manifest when approved. Evidence files: docs/round6/results/E-22/result.md. Feedback to the paper: E22 support: C11 may report measured spread. Null: Spread small: single-wording comparisons allowed with caveat. Contrary: Large spread: paper requires multiple wordings. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-043"></a>

## R6-043 - Audit telemetry fields and audit export

- **Goal**: Record per-call latency, stop reason, cache read and write separately, runtime, weight format and quantisation for local models; export the audit as redacted JSON lines with a per-configuration summary table
- **Paper claims served**: C11-R3, C11-R4 (theme T9, Telemetry and budget)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; build; offline; R6-001
- **Files and area**: src/ai/audit.cpp, include/midigenesis/ai/audit.h
- **Preregistered hypothesis and analysis**: Behaviour: telemetry needed by E13/E22 exists (C11-R3). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"`; New fields present for mock calls; export contains no prompt text or credentials
- **Data and fixtures**: Mock calls.
- **Null result**: Behaviour not achieved: Any field missing or export leaks content.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-043 Audit telemetry fields and audit export. Goal: Record per-call latency, stop reason, cache read and write separately, runtime, weight format and quantisation for local models; export the audit as redacted JSON lines with a per-configuration summary table. Paper claims served (docs/lab/round6/inventory.md rows): C11-R3, C11-R4; theme T9 (Telemetry and budget). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/ai/audit.cpp, include/midigenesis/ai/audit.h; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-043-audit-telemetry-fields-and-audit-export; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-043. Work autonomously and record these documented defaults in Clarifications: Q: Content in export? A: Never; counts and codes only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-043. Architecture: src/ai, Qt-free part. Files: src/ai/audit.cpp, include/midigenesis/ai/audit.h. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock calls. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: telemetry needed by E13/E22 exists (C11-R3).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-043. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-043. Test-first: write the failing tests core.r6_audit_fields, cli.r6_audit_export before the code, then implement in src/ai/audit.cpp, include/midigenesis/ai/audit.h, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_audit_fields|cli\.r6_audit_export)"`, write the evidence files (export goldens), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-043. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-043. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_audit_fields|cli\.r6_audit_export)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-043. Done when: New fields present for mock calls; export contains no prompt text or credentials. Evidence files: export goldens. Feedback to the paper: Report to the research lead which inventory rows (C11-R3, C11-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-044"></a>

## R6-044 - Pin-model option

- **Goal**: The person can pin an exact model id instead of the newest Opus; experiments always pin; the pinned id and any capability probe result are recorded
- **Paper claims served**: C11-R2 (theme T9, Telemetry and budget)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; build; offline; R6-001
- **Files and area**: src/ai/claude_connect.cpp, src/ai/model_parameters.cpp
- **Preregistered hypothesis and analysis**: Behaviour: runs are tied to a model version (C11-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_pin_model)"`; Pinned id used for every call; no silent change when a newer model appears
- **Data and fixtures**: Mock model list.
- **Null result**: Behaviour not achieved: A pinned run uses another model.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-044 Pin-model option. Goal: The person can pin an exact model id instead of the newest Opus; experiments always pin; the pinned id and any capability probe result are recorded. Paper claims served (docs/lab/round6/inventory.md rows): C11-R2; theme T9 (Telemetry and budget). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/ai/claude_connect.cpp, src/ai/model_parameters.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-044-pin-model-option; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-044. Work autonomously and record these documented defaults in Clarifications: Q: Default? A: Newest Opus stays the default for normal use (owner MG-587). Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-044. Architecture: src/ai. Files: src/ai/claude_connect.cpp, src/ai/model_parameters.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock model list. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: runs are tied to a model version (C11-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-044. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-044. Test-first: write the failing tests core.r6_pin_model before the code, then implement in src/ai/claude_connect.cpp, src/ai/model_parameters.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_pin_model)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-044. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-044. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_pin_model)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-044. Done when: Pinned id used for every call; no silent change when a newer model appears. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C11-R2) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-045"></a>

## R6-045 - Requested-form completion check, cap-hit counters and retry alignment

- **Goal**: Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief; align retry rules with the documented policy (5xx handling stated in docs)
- **Paper claims served**: C12-R1, C12-R2, C12-R3, C12-R4 (theme T9, Telemetry and budget)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; build; offline; R6-007
- **Files and area**: src/ai/budget.cpp, src/workspace/retry_policy.cpp
- **Preregistered hypothesis and analysis**: Behaviour: budget behaviour is measurable (C12). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"`; Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged
- **Data and fixtures**: Mock replies.
- **Null result**: Behaviour not achieved: Any counter or check missing.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-045 Requested-form completion check, cap-hit counters and retry alignment. Goal: Count cap hits per call class; check a whole multi-call plan against the role's share up front; after a normally ended plan compare delivered sections, length and tempo with the brief; align retry rules with the documented policy (5xx handling stated in docs). Paper claims served (docs/lab/round6/inventory.md rows): C12-R1, C12-R2, C12-R3, C12-R4; theme T9 (Telemetry and budget). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/ai/budget.cpp, src/workspace/retry_policy.cpp; predecessors R6-007. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-045-requested-form-completion-check-cap-hit-counters; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-045. Work autonomously and record these documented defaults in Clarifications: Q: Auto-resend? A: Never for uncertain requests; unchanged. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-045. Architecture: src/ai and workspace. Files: src/ai/budget.cpp, src/workspace/retry_policy.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Mock replies. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: budget behaviour is measurable (C12).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-045. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-045. Test-first: write the failing tests core.r6_cap_hits, core.r6_plan_budget_precheck, core.r6_requested_form before the code, then implement in src/ai/budget.cpp, src/workspace/retry_policy.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-045. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-045. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_cap_hits|core\.r6_plan_budget_precheck|core\.r6_requested_form)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-045. Done when: Counters increment on mock cap hits; precheck refuses an over-share plan; incomplete form flagged. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C12-R1, C12-R2, C12-R3, C12-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-046"></a>

## R6-046 - E13 telemetry and stored-attempt mining

- **Goal**: Run E13 on existing logs and stored attempts (0 USD)
- **Paper claims served**: C12-R1, C12-R3, C11-R4, C01-R2 (theme T9, Telemetry and budget)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; experiment; offline; R6-002, R6-043
- **Files and area**: tests/r6/e13/, docs/round6/results/E-13/
- **Preregistered hypothesis and analysis**: E13: From existing logs and stored attempts: what are cap-hit, refusal, malformed and repair-recovery rates per provider and call class? Primary metric: Repair-turn recovery rate of malformed or inadmissible plans. Analysis: Wilson intervals; no inferential comparison across providers (observational). Falsifier: Repair recovers fewer than half of failures.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e13)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Existing redacted audit logs and MG-624 drafts.
- **Null result**: E13 null: Too few records: reported as such. Contrary: Rates contradict paper text: text corrected.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-046 E13 telemetry and stored-attempt mining. Goal: Run E13 on existing logs and stored attempts (0 USD). Paper claims served (docs/lab/round6/inventory.md rows): C12-R1, C12-R3, C11-R4, C01-R2; theme T9 (Telemetry and budget). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e13/, docs/round6/results/E-13/; predecessors R6-002, R6-043. Preregistered entry: E13 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-046-e13-telemetry-and-stored-attempt-mining; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-046. Work autonomously and record these documented defaults in Clarifications: Q: Raw transcripts? A: Not used; counts only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-046. Architecture: Experiment via runner. Files: tests/r6/e13/, docs/round6/results/E-13/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Existing redacted audit logs and MG-624 drafts. Experiment design and analysis: E13 design: Observational census of existing redacted audit logs and MG-624 drafts; no new calls. Units: All existing records (census); rates with Wilson intervals; n reported per cell. Primary: Repair-turn recovery rate of malformed or inadmissible plans. Secondary: Cap-hit rate per call class; refusal rate per provider; stop-reason table. Analysis: Wilson intervals; no inferential comparison across providers (observational). Stopping: Census. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-046. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E13 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-046. Test-first: write the failing tests research.r6_e13 before the code, then implement in tests/r6/e13/, docs/round6/results/E-13/, then evidence. Experiment order: freeze check of E13 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e13)"`, write the evidence files (docs/round6/results/E-13/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-046. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E13 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-046. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e13)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E13`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-046. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-13/result.md. Feedback to the paper: E13 support: C01/C12 may cite observed rates as observational. Null: Too few records: reported as such. Contrary: Rates contradict paper text: text corrected. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-047"></a>

## R6-047 - Tool-result redaction and loopback-bind check

- **Goal**: Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address; audit allowlisted and user-added hosts for relay endpoints
- **Paper claims served**: C10-R2, C10-R1, C10-R3 (theme T10, Privacy measurement)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; build; offline; R6-001
- **Files and area**: src/ai/privacy.cpp, src/ai/connection_status.cpp
- **Preregistered hypothesis and analysis**: Behaviour: tool results follow the same privacy path (C10-R2). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"`; Planted secrets in tool results are redacted; non-loopback bind raises a warning
- **Data and fixtures**: Planted tool results.
- **Null result**: Behaviour not achieved: A planted secret reaches a payload.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-047 Tool-result redaction and loopback-bind check. Goal: Apply redaction and the turn cap to tool-result text; warn when a local model server listens on a non-loopback address; audit allowlisted and user-added hosts for relay endpoints. Paper claims served (docs/lab/round6/inventory.md rows): C10-R2, C10-R1, C10-R3; theme T10 (Privacy measurement). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/ai/privacy.cpp, src/ai/connection_status.cpp; predecessors R6-001. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-047-tool-result-redaction-and-loopback-bind-check; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-047. Work autonomously and record these documented defaults in Clarifications: Q: Block or warn on bind? A: Warn and require consent; no silent connect. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-047. Architecture: src/ai. Files: src/ai/privacy.cpp, src/ai/connection_status.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Planted tool results. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: tool results follow the same privacy path (C10-R2).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-047. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-047. Test-first: write the failing tests core.r6_tool_result_redaction, core.r6_loopback_bind_check before the code, then implement in src/ai/privacy.cpp, src/ai/connection_status.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-047. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-047. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_tool_result_redaction|core\.r6_loopback_bind_check)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-047. Done when: Planted secrets in tool results are redacted; non-loopback bind raises a warning. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C10-R2, C10-R1, C10-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-048"></a>

## R6-048 - E15 canary egress test

- **Goal**: Run E15: offline runs with canaries through a logging loopback mock; optional owner-run OS packet capture
- **Paper claims served**: C10-R1, C10-R3, C10-R4 (theme T10, Privacy measurement)
- **Phase, kind, cost, predecessors**: Round 6 telemetry and privacy; experiment; offline; R6-002, R6-047
- **Files and area**: tests/r6/e15/, docs/round6/results/E-15/
- **Preregistered hypothesis and analysis**: E15: During full offline runs, does any canary string leave the process, and do enabled-provider runs send only declared categories? Primary metric: Count of outbound connections and canary occurrences outside loopback in offline runs. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Falsifier: Any outbound connection or canary egress in an offline run.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 briefs with canary strings.
- **Null result**: E15 null: n/a. Contrary: Egress found: C10 corrected; bug filed.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-048 E15 canary egress test. Goal: Run E15: offline runs with canaries through a logging loopback mock; optional owner-run OS packet capture. Paper claims served (docs/lab/round6/inventory.md rows): C10-R1, C10-R3, C10-R4; theme T10 (Privacy measurement). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e15/, docs/round6/results/E-15/; predecessors R6-002, R6-047. Preregistered entry: E15 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-048-e15-canary-egress-test; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-048. Work autonomously and record these documented defaults in Clarifications: Q: Packet capture? A: Optional owner-run arm (pktmon); default result uses the loopback mock and process audit. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-048. Architecture: Experiment via runner. Files: tests/r6/e15/, docs/round6/results/E-15/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs with canary strings. Experiment design and analysis: E15 design: Offline runs with canaries in briefs and notes; mock-provider runs through a logging loopback mock; optional owner-run pktmon capture. Units: 24 briefs x full offline flow (census). Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Primary: Count of outbound connections and canary occurrences outside loopback in offline runs. Secondary: Payload category census on mock runs; transcript content census. Analysis: Descriptive census of a frozen set: no inferential test; any single mismatch falsifies; report count and Wilson 95% interval for the identity rate. Stopping: Census. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-048. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E15 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-048. Test-first: write the failing tests research.r6_e15 before the code, then implement in tests/r6/e15/, docs/round6/results/E-15/, then evidence. Experiment order: freeze check of E15 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e15)"`, write the evidence files (docs/round6/results/E-15/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-048. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E15 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-048. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e15)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E15`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-048. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-15/result.md. Feedback to the paper: E15 support: C10 may cite measured offline behaviour (process scope, plus OS capture if run). Null: n/a. Contrary: Egress found: C10 corrected; bug filed. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-049"></a>

## R6-049 - Human-referenced bands and style-band diagnosis

- **Goal**: Store published human-reference statistics (with citation, measure definition and population) as bands for matching metrics only; diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated
- **Paper claims served**: C15-R1, C16-R2, C16-R4, C13-R2, C15-R3 (theme T12, Selection and metric honesty)
- **Phase, kind, cost, predecessors**: Round 6 metric and selection honesty; build; offline; R6-006
- **Files and area**: src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp
- **Preregistered hypothesis and analysis**: Behaviour: references are explicit and matched (C15-R1, C16-R4). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges)"`; Every band cites a source and its measure; mismatched definitions are refused; genre specialist no longer treats ranges as hard
- **Data and fixtures**: Published statistics only; no corpora copied.
- **Null result**: Behaviour not achieved: A band without citation or with a mismatched measure is used.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-049 Human-referenced bands and style-band diagnosis. Goal: Store published human-reference statistics (with citation, measure definition and population) as bands for matching metrics only; diagnose a song against bands; treat genre ranges as soft everywhere (genre specialist included); label loop-vs-form discrimination as unvalidated. Paper claims served (docs/lab/round6/inventory.md rows): C15-R1, C16-R2, C16-R4, C13-R2, C15-R3; theme T12 (Selection and metric honesty). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp; predecessors R6-006. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-049-human-referenced-bands-and-style-band-diagnosis; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-049. Work autonomously and record these documented defaults in Clarifications: Q: Downloads? A: None; numbers transcribed with citations. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-049. Architecture: mg_core analysis; orchestration change. Files: src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Published statistics only; no corpora copied. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: references are explicit and matched (C15-R1, C16-R4).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-049. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-049. Test-first: write the failing tests core.r6_style_bands, core.r6_genre_soft_ranges before the code, then implement in src/analysis/metric_style.cpp, src/orchestration/genre_specialist.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges)"`, write the evidence files (docs/round6/style-bands.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-049. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-049. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_style_bands|core\.r6_genre_soft_ranges)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-049. Done when: Every band cites a source and its measure; mismatched definitions are refused; genre specialist no longer treats ranges as hard. Evidence files: docs/round6/style-bands.md. Feedback to the paper: Report to the research lead which inventory rows (C15-R1, C16-R2, C16-R4, C13-R2, C15-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-050"></a>

## R6-050 - E09 seed variance

- **Goal**: Run E09
- **Paper claims served**: C13-R4, C13-R1 (theme T12, Selection and metric honesty)
- **Phase, kind, cost, predecessors**: Round 6 metric and selection honesty; experiment; offline; R6-002, R6-005
- **Files and area**: tests/r6/e09/, docs/round6/results/E-09/
- **Preregistered hypothesis and analysis**: E09: How large is seed-to-seed variance relative to between-brief variance for each metric and the composite? Primary metric: ICC(1) of the composite (between-brief share of variance). Analysis: One-way random-effects ICC with brief-cluster bootstrap CI. Falsifier: Composite ICC < 0.5 (seed noise dominates brief differences).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e09)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 briefs.
- **Null result**: E09 null: n/a (estimation). Contrary: Seed noise dominates: single-seed comparisons removed from the paper.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-050 E09 seed variance. Goal: Run E09. Paper claims served (docs/lab/round6/inventory.md rows): C13-R4, C13-R1; theme T12 (Selection and metric honesty). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e09/, docs/round6/results/E-09/; predecessors R6-002, R6-005. Preregistered entry: E09 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-050-e09-seed-variance; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-050. Work autonomously and record these documented defaults in Clarifications: Q: Seeds? A: 20 per brief from the 20261203 family. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-050. Architecture: Experiment via runner. Files: tests/r6/e09/, docs/round6/results/E-09/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs. Experiment design and analysis: E09 design: Same generator spec, 20 seeds per brief; no arms. Units: 24 briefs x 20 seeds; ICC precision: bootstrap CI half-width about 0.1. Primary: ICC(1) of the composite (between-brief share of variance). Secondary: Per-metric ICC; per-metric seed SD. Analysis: One-way random-effects ICC with brief-cluster bootstrap CI. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-050. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E09 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-050. Test-first: write the failing tests research.r6_e09 before the code, then implement in tests/r6/e09/, docs/round6/results/E-09/, then evidence. Experiment order: freeze check of E09 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e09)"`, write the evidence files (docs/round6/results/E-09/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-050. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E09 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-050. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e09)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E09`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-050. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-09/result.md. Feedback to the paper: E09 support: C13 may report the variance share and require seed intervals. Null: n/a (estimation). Contrary: Seed noise dominates: single-seed comparisons removed from the paper. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-051"></a>

## R6-051 - E10 composite exploitation probe

- **Goal**: Run E10
- **Paper claims served**: C13-R3 (theme T12, Selection and metric honesty)
- **Phase, kind, cost, predecessors**: Round 6 metric and selection honesty; experiment; offline; R6-002, R6-012, R6-007
- **Files and area**: tests/r6/e10/, docs/round6/results/E-10/
- **Preregistered hypothesis and analysis**: E10: Does optimising the composite raise it while adherence or guard metrics degrade, with and without guards? Primary metric: Fraction of runs where composite rises while R6-007 adherence pass rate falls (unguarded arm). Analysis: Wilson interval for the primary; paired difference with McNemar exact test. Falsifier: Primary fraction is 0 with upper bound < 0.05 (no exploitation observed).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e10)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 songs.
- **Null result**: E10 null: Guards show no difference: reported. Contrary: Guards increase exploitation: reported and guards revised.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-051 E10 composite exploitation probe. Goal: Run E10. Paper claims served (docs/lab/round6/inventory.md rows): C13-R3; theme T12 (Selection and metric honesty). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e10/, docs/round6/results/E-10/; predecessors R6-002, R6-012, R6-007. Preregistered entry: E10 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-051-e10-composite-exploitation-probe; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-051. Work autonomously and record these documented defaults in Clarifications: Q: Campaign size? A: Fixed in E10. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-051. Architecture: Experiment via runner. Files: tests/r6/e10/, docs/round6/results/E-10/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs. Experiment design and analysis: E10 design: Campaign arms: unguarded vs guarded (R6-012); baseline: random search with equal evaluations. Units: 24 songs x 3 seeds per arm; paired by song. Primary: Fraction of runs where composite rises while R6-007 adherence pass rate falls (unguarded arm). Secondary: Same in guarded arm; difference guarded minus unguarded. Analysis: Wilson interval for the primary; paired difference with McNemar exact test. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-051. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E10 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-051. Test-first: write the failing tests research.r6_e10 before the code, then implement in tests/r6/e10/, docs/round6/results/E-10/, then evidence. Experiment order: freeze check of E10 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e10)"`, write the evidence files (docs/round6/results/E-10/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-051. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E10 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-051. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e10)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E10`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-051. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-10/result.md. Feedback to the paper: E10 support: C13 may cite exploitation as observed and guards as reducing it (if paired test supports). Null: Guards show no difference: reported. Contrary: Guards increase exploitation: reported and guards revised. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-052"></a>

## R6-052 - E11 X7b selection comparison and missingness audit

- **Goal**: Run E11
- **Paper claims served**: C14-R1, C14-R2, C14-R4 (theme T12, Selection and metric honesty)
- **Phase, kind, cost, predecessors**: Round 6 metric and selection honesty; experiment; offline; R6-002, R6-010, R6-007
- **Files and area**: tests/r6/e11/, docs/round6/results/E-11/
- **Preregistered hypothesis and analysis**: E11: Do Pareto, composite, Chebyshev and weight-sweep selection pick candidates with different adherence, and how often are objectives missing? Primary metric: Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite. Analysis: Exact McNemar on paired top-pick pass; Holm across the 3 comparisons. Falsifier: Pareto top-pick adherence not different from composite (Holm p >= 0.05).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e11)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Candidate pools from R6-004 briefs.
- **Null result**: E11 null: Paper states rankers did not differ on adherence on these pools. Contrary: Composite beats Pareto: reported.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-052 E11 X7b selection comparison and missingness audit. Goal: Run E11. Paper claims served (docs/lab/round6/inventory.md rows): C14-R1, C14-R2, C14-R4; theme T12 (Selection and metric honesty). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e11/, docs/round6/results/E-11/; predecessors R6-002, R6-010, R6-007. Preregistered entry: E11 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-052-e11-x7b-selection-comparison-and-missingness-aud; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-052. Work autonomously and record these documented defaults in Clarifications: Q: Pool size? A: Fixed in E11. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-052. Architecture: Experiment via runner. Files: tests/r6/e11/, docs/round6/results/E-11/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Candidate pools from R6-004 briefs. Experiment design and analysis: E11 design: Same candidate pools ranked by four rankers; objective-conflict diagnostic recorded per pool. Units: 48 pools of 32 candidates; paired by pool. Primary: Adherence pass rate (R6-007) of the top-ranked candidate, Pareto vs composite. Secondary: Chebyshev and sweep vs composite; missingness rate per pool; Kendall tau of objectives. Analysis: Exact McNemar on paired top-pick pass; Holm across the 3 comparisons. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-052. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E11 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-052. Test-first: write the failing tests research.r6_e11 before the code, then implement in tests/r6/e11/, docs/round6/results/E-11/, then evidence. Experiment order: freeze check of E11 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e11)"`, write the evidence files (docs/round6/results/E-11/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-052. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E11 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-052. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e11)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E11`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-052. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-11/result.md. Feedback to the paper: E11 support: C14 may say selection rule changes outcomes, with conflict diagnostic. Null: Paper states rankers did not differ on adherence on these pools. Contrary: Composite beats Pareto: reported. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-053"></a>

## R6-053 - E02 plan ablation suite

- **Goal**: Run E02: full plan vs flat, THEME stripped, FOLLOW HARMONY stripped, REGISTER off, independent role context
- **Paper claims served**: C02-R1, C17-R1, C15-R4, C15-R3 (theme T3, Plan ablation suite (offline))
- **Phase, kind, cost, predecessors**: Round 6 plan ablation and album; experiment; offline; R6-002, R6-007, R6-011
- **Files and area**: tests/r6/e02/, docs/round6/results/E-02/
- **Preregistered hypothesis and analysis**: E02: Does each plan element (form, THEME reuse, FOLLOW HARMONY, REGISTER, role context) improve the plan-adherence it is meant to control? Primary metric: Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, role-plan adherence), paired difference full minus ablated. Analysis: Wilcoxon signed-rank per contrast, Holm across the 5 contrasts at alpha 0.05; Hodges-Lehmann shift with bootstrap 95% CI (10,000, seed 20261203). Secondaries Holm within family. Falsifier: An element whose removal does not lower its own adherence measure (Holm p >= 0.05 or CI includes 0).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 MGL songs and briefs.
- **Null result**: E02 null: The element is described as declared but not shown to matter; the paper drops any implied benefit. Contrary: Removing the element improves adherence: the paper reports it and the element's role is questioned.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-053 E02 plan ablation suite. Goal: Run E02: full plan vs flat, THEME stripped, FOLLOW HARMONY stripped, REGISTER off, independent role context. Paper claims served (docs/lab/round6/inventory.md rows): C02-R1, C17-R1, C15-R4, C15-R3; theme T3 (Plan ablation suite (offline)). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e02/, docs/round6/results/E-02/; predecessors R6-002, R6-007, R6-011. Preregistered entry: E02 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-053-e02-plan-ablation-suite; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-053. Work autonomously and record these documented defaults in Clarifications: Q: Ablation by edit? A: Mechanical MGL rewrites, frozen as files before the run. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-053. Architecture: Experiment via runner. Files: tests/r6/e02/, docs/round6/results/E-02/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 MGL songs and briefs. Experiment design and analysis: E02 design: Arms: full plan (baseline) vs five ablations, one element removed each: flat single SECTION; THEME stripped; FOLLOW HARMONY stripped; REGISTER off; independent role context. Plus a looped-control arm (one section repeated) for the loop-vs-form check. Units: 24 R6-004 songs/briefs x 5 seeds; unit = brief (seed mean). Paired design; with n=24 Wilcoxon signed-rank has about 0.8 power for a standardised paired effect of 0.75 at Holm-adjusted alpha 0.01 (5 contrasts). Primary: Element-specific adherence pass rate from R6-007 (per ablation the field the element controls: section structure, motif recurrence, chord fit, register collisions, role-plan adherence), paired difference full minus ablated. Secondary: Seam metrics, motif_recurrence, chord_tone_ratio, register_collisions, crossings; loop-vs-form separation of repetition metrics (AUC with bootstrap CI). Analysis: Wilcoxon signed-rank per contrast, Holm across the 5 contrasts at alpha 0.05; Hodges-Lehmann shift with bootstrap 95% CI (10,000, seed 20261203). Secondaries Holm within family. Stopping: Fixed n; no interim looks. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-053. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E02 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-053. Test-first: write the failing tests research.r6_e02 before the code, then implement in tests/r6/e02/, docs/round6/results/E-02/, then evidence. Experiment order: freeze check of E02 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e02)"`, write the evidence files (docs/round6/results/E-02/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-053. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E02 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-053. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e02)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E02`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-053. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-02/result.md. Feedback to the paper: E02 support: C02/C17/C15 may cite which plan elements measurably control their target fields offline. Null: The element is described as declared but not shown to matter; the paper drops any implied benefit. Contrary: Removing the element improves adherence: the paper reports it and the element's role is questioned. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-054"></a>

## R6-054 - E03 X3b parameter adherence

- **Goal**: Run E03
- **Paper claims served**: C03-R2, C16-R1, C16-R3, C17-R4 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan ablation and album; experiment; offline; R6-002, R6-015, R6-013
- **Files and area**: tests/r6/e03/, docs/round6/results/E-03/
- **Preregistered hypothesis and analysis**: E03: Do settable parameters (density, energy, swing, velocity, TENSION) move their measured counterparts monotonically, including fractional values? Primary metric: Median per-song Spearman rho between set and measured value, per parameter. Analysis: Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters. Falsifier: Median rho < 0.9 for a parameter, or any dead zone remains after R6-015.
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e03)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Parameter grid on R6-004 songs.
- **Null result**: E03 null: Parameter is listed as weakly controlled; claim limited. Contrary: A parameter acts against its name: reported and the parameter text corrected.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-054 E03 X3b parameter adherence. Goal: Run E03. Paper claims served (docs/lab/round6/inventory.md rows): C03-R2, C16-R1, C16-R3, C17-R4; theme T7 (Plan-field realisation and seams). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e03/, docs/round6/results/E-03/; predecessors R6-002, R6-015, R6-013. Preregistered entry: E03 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-054-e03-x3b-parameter-adherence; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-054. Work autonomously and record these documented defaults in Clarifications: Q: Grid? A: Fixed in E03. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-054. Architecture: Experiment via runner. Files: tests/r6/e03/, docs/round6/results/E-03/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Parameter grid on R6-004 songs. Experiment design and analysis: E03 design: Grid over each parameter (11 levels incl. fractional) on fixed songs; baseline: shuffled pairing of set and measured values (permutation null); interaction arm TENSION x ENERGY (3x3). Units: 8 songs x 11 levels x 3 seeds per parameter. Spearman rho per song; precision: bootstrap CI half-width <= 0.1 at rho near 0.9 with 33 points per song. Primary: Median per-song Spearman rho between set and measured value, per parameter. Secondary: Dead-zone detection (adjacent levels with identical output); interaction coefficient; fraction of parameter changes with no effect. Analysis: Median rho with percentile bootstrap CI (songs resampled); permutation test against shuffled pairing; Holm across parameters. Stopping: Fixed grid. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-054. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E03 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-054. Test-first: write the failing tests research.r6_e03 before the code, then implement in tests/r6/e03/, docs/round6/results/E-03/, then evidence. Experiment order: freeze check of E03 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e03)"`, write the evidence files (docs/round6/results/E-03/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-054. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E03 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-054. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e03)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E03`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-054. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-03/result.md. Feedback to the paper: E03 support: C16 may say parameters are settable and act monotonically within the tested range. Null: Parameter is listed as weakly controlled; claim limited. Contrary: A parameter acts against its name: reported and the parameter text corrected. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-055"></a>

## R6-055 - E17 seam baseline

- **Goal**: Run E17
- **Paper claims served**: C02-R3, C17-R3 (theme T7, Plan-field realisation and seams)
- **Phase, kind, cost, predecessors**: Round 6 plan ablation and album; experiment; offline; R6-002, R6-014
- **Files and area**: tests/r6/e17/, docs/round6/results/E-17/
- **Preregistered hypothesis and analysis**: E17: Do boundary-aware engines improve seam metrics over current engines? Primary metric: Cadence-at-boundary rate (R6-014 seam metric), paired difference. Analysis: Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries. Falsifier: No improvement (p >= 0.05).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e17)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: R6-004 songs.
- **Null result**: E17 null: Seams described as unmeasured benefit. Contrary: Worse seams: reported; mode stays off.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-055 E17 seam baseline. Goal: Run E17. Paper claims served (docs/lab/round6/inventory.md rows): C02-R3, C17-R3; theme T7 (Plan-field realisation and seams). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e17/, docs/round6/results/E-17/; predecessors R6-002, R6-014. Preregistered entry: E17 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-055-e17-seam-baseline; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-055. Work autonomously and record these documented defaults in Clarifications: Q: Metric validity? A: Seam metrics stay diagnostics. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-055. Architecture: Experiment via runner. Files: tests/r6/e17/, docs/round6/results/E-17/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 songs. Experiment design and analysis: E17 design: Arms: current engines (baseline) vs boundary-aware (R6-014); same plans and seeds. Units: 24 songs x 5 seeds; paired by song; same power argument as E02 for one contrast at alpha 0.05 (d about 0.6). Primary: Cadence-at-boundary rate (R6-014 seam metric), paired difference. Secondary: Pitch jump and density step at seams; within-section metrics unchanged (non-inferiority, margin 0.05). Analysis: Wilcoxon signed-rank; Hodges-Lehmann CI; Holm for secondaries. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-055. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E17 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-055. Test-first: write the failing tests research.r6_e17 before the code, then implement in tests/r6/e17/, docs/round6/results/E-17/, then evidence. Experiment order: freeze check of E17 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e17)"`, write the evidence files (docs/round6/results/E-17/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-055. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E17 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-055. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e17)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E17`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-055. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-17/result.md. Feedback to the paper: E17 support: C02/C17 may cite a seam improvement as diagnostic. Null: Seams described as unmeasured benefit. Contrary: Worse seams: reported; mode stays off. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-056"></a>

## R6-056 - Album checks: palette, signature, arc baseline and order profiles

- **Goal**: Check the declared album palette and harmonic signature on realised tracks; arc check reports a shuffled-order baseline distribution; order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold
- **Paper claims served**: C18-R1, C18-R3, C18-R4 (theme T13, Album structure)
- **Phase, kind, cost, predecessors**: Round 6 plan ablation and album; build; offline; R6-019
- **Files and area**: src/composer/album.cpp, src/composer/album_metrics.cpp, src/workspace/album_store.cpp
- **Preregistered hypothesis and analysis**: Behaviour: album constraints are checked, not only declared (C18). (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"`; Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported
- **Data and fixtures**: Album fixtures from R6-004 songs.
- **Null result**: Behaviour not achieved: A declared album constraint is never checked.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-056 Album checks: palette, signature, arc baseline and order profiles. Goal: Check the declared album palette and harmonic signature on realised tracks; arc check reports a shuffled-order baseline distribution; order profiles selectable (not one hard-coded arc); cross-track duplication screen with a stated threshold. Paper claims served (docs/lab/round6/inventory.md rows): C18-R1, C18-R3, C18-R4; theme T13 (Album structure). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files src/composer/album.cpp, src/composer/album_metrics.cpp, src/workspace/album_store.cpp; predecessors R6-019. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-056-album-checks-palette-signature-arc-baseline-and; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-056. Work autonomously and record these documented defaults in Clarifications: Q: Default arc? A: None preselected; the person chooses a profile. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-056. Architecture: mg_core composer and workspace. Files: src/composer/album.cpp, src/composer/album_metrics.cpp, src/workspace/album_store.cpp. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Album fixtures from R6-004 songs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: album constraints are checked, not only declared (C18).
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-056. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-056. Test-first: write the failing tests core.r6_album_palette, core.r6_album_arc_shuffle, core.r6_album_dup_screen before the code, then implement in src/composer/album.cpp, src/composer/album_metrics.cpp, src/workspace/album_store.cpp, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)"`, write the evidence files (core test logs), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-056. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-056. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(core\.r6_album_palette|core\.r6_album_arc_shuffle|core\.r6_album_dup_screen)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-056. Done when: Palette violations flagged; arc report shows observed vs shuffle percentile; duplication threshold reported. Evidence files: core test logs. Feedback to the paper: Report to the research lead which inventory rows (C18-R1, C18-R3, C18-R4) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-057"></a>

## R6-057 - E12 RQ18 offline album experiment

- **Goal**: Run E12
- **Paper claims served**: C18-R1, C18-R2, C18-R3, C18-R4 (theme T13, Album structure)
- **Phase, kind, cost, predecessors**: Round 6 plan ablation and album; experiment; offline; R6-002, R6-056
- **Files and area**: tests/r6/e12/, docs/round6/results/E-12/
- **Preregistered hypothesis and analysis**: E12: Does a shared album bible raise cross-track coherence measures over independent tracks, and is the arc check better than a shuffled-order baseline? Primary metric: Cross-track motif link rate (R6-019), shared vs independent. Analysis: Mann-Whitney U across albums; Hodges-Lehmann shift with bootstrap CI; Holm for secondaries. Falsifier: Link rate not higher with the bible (p >= 0.05).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(research\.r6_e12)"`; Registered analysis ran; result recorded with manifest
- **Data and fixtures**: Album briefs in R6-004.
- **Null result**: E12 null: Album layer described as declared constraints without a measured effect. Contrary: Independent tracks link more: reported.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-057 E12 RQ18 offline album experiment. Goal: Run E12. Paper claims served (docs/lab/round6/inventory.md rows): C18-R1, C18-R2, C18-R3, C18-R4; theme T13 (Album structure). Users: the engineering agent running the experiment, the research lead integrating the result, the owner. Scope: files tests/r6/e12/, docs/round6/results/E-12/; predecessors R6-002, R6-056. Preregistered entry: E12 in docs/round6/experiments-r6.md (frozen). Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-057-e12-rq18-offline-album-experiment; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-057. Work autonomously and record these documented defaults in Clarifications: Q: LLM? A: None; offline engines only. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-057. Architecture: Experiment via runner. Files: tests/r6/e12/, docs/round6/results/E-12/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Album briefs in R6-004. Experiment design and analysis: E12 design: Arms: shared bible vs independent tracks vs shared bible with shuffled order (baseline for arc). Units: 12 albums x 6 tracks per arm; unit = album. Primary: Cross-track motif link rate (R6-019), shared vs independent. Secondary: Palette conformity; arc percentile vs shuffle; duplication screen hits. Analysis: Mann-Whitney U across albums; Hodges-Lehmann shift with bootstrap CI; Holm for secondaries. Stopping: Fixed n. Exclusions: Only pre-declared technical failures (crash with recorded exit code, timeout, provider error) are excluded; every exclusion is counted and listed in attempts.jsonl; no exclusion based on a metric value.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-057. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named, preregistration E12 matched), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-057. Test-first: write the failing tests research.r6_e12 before the code, then implement in tests/r6/e12/, docs/round6/results/E-12/, then evidence. Experiment order: freeze check of E12 by the R6-002 runner, mock or dry run, registered run, analysis exactly as registered, result file with outcome. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(research\.r6_e12)"`, write the evidence files (docs/round6/results/E-12/result.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-057. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Compare the analysis in plan and tasks with the frozen entry E12 word for word: primary metric, test, alpha, correction, interval, stopping and exclusion rules; any difference is fixed or logged as a deviation before the first run. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-057. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(research\.r6_e12)" -j 8` plus the core-release tests. Run with `python -I scripts/r6/run_experiment.py E12`; offline, zero outbound connections. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-057. Done when: Registered analysis ran; result recorded with manifest. Evidence files: docs/round6/results/E-12/result.md. Feedback to the paper: E12 support: C18 may cite offline album coherence effects. Null: Album layer described as declared constraints without a measured effect. Contrary: Independent tracks link more: reported. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-058"></a>

## R6-058 - Evidence bridge to the paper

- **Goal**: A results registry listing every E-NN with outcome, primary estimate, interval, MDE, manifest hash and the claim/reason it informs, for the research lead; null and contrary results listed like supporting ones
- **Paper claims served**: C20-R3 (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 integration; research-only; offline; R6-002
- **Files and area**: docs/round6/results/README.md, scripts/r6/results_registry.py
- **Preregistered hypothesis and analysis**: Behaviour: results flow to the paper without selection. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(governance\.r6_results_registry)"`; Registry lists all 22 entries with status (not run / mock only / run) and validates against result files
- **Data and fixtures**: Result files.
- **Null result**: Behaviour not achieved: An entry with a run result is missing or its outcome differs from the result file.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-058 Evidence bridge to the paper. Goal: A results registry listing every E-NN with outcome, primary estimate, interval, MDE, manifest hash and the claim/reason it informs, for the research lead; null and contrary results listed like supporting ones. Paper claims served (docs/lab/round6/inventory.md rows): C20-R3; theme T1 (Experiment harness and evidence flow). Users: the engineering lead, feature agents and the research lead. Scope: files docs/round6/results/README.md, scripts/r6/results_registry.py; predecessors R6-002. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-058-evidence-bridge-to-the-paper; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-058. Work autonomously and record these documented defaults in Clarifications: Q: Who edits the paper? A: Only the research lead. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-058. Architecture: Python with `python -I`. Files: docs/round6/results/README.md, scripts/r6/results_registry.py. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: Result files. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: results flow to the paper without selection.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-058. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-058. Test-first: write the failing tests governance.r6_results_registry before the code, then implement in docs/round6/results/README.md, scripts/r6/results_registry.py, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(governance\.r6_results_registry)"`, write the evidence files (docs/round6/results/registry.json), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-058. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-058. No native build: run the Python checks with `python -I` and `ctest --preset windows-msvc-release -R "^(governance|docs)\."`. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-058. Done when: Registry lists all 22 entries with status (not run / mock only / run) and validates against result files. Evidence files: docs/round6/results/registry.json. Feedback to the paper: Report to the research lead which inventory rows (C20-R3) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-059"></a>

## R6-059 - Round 6 scripted journeys

- **Goal**: End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline
- **Paper claims served**: cross-cutting (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 integration; build; offline; R6-007, R6-008, R6-025
- **Files and area**: tests/journeys/r6/
- **Preregistered hypothesis and analysis**: Behaviour: instruments work together. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(cli\.r6_journeys)"`; All journeys pass offline with zero outbound connections
- **Data and fixtures**: R6-004 briefs.
- **Null result**: Behaviour not achieved: Any journey fails.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-059 Round 6 scripted journeys. Goal: End-to-end CLI and MCP journeys: brief to plan to song, adherence, screen, reproduce, export report, promote; offline. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T1); theme T1 (Experiment harness and evidence flow). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files tests/journeys/r6/; predecessors R6-007, R6-008, R6-025. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-059-round-6-scripted-journeys; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-059. Work autonomously and record these documented defaults in Clarifications: Q: GUI? A: Not in scripted journeys; covered by existing UX tests. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-059. Architecture: Tests only. Files: tests/journeys/r6/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: R6-004 briefs. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: instruments work together.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-059. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-059. Test-first: write the failing tests cli.r6_journeys before the code, then implement in tests/journeys/r6/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(cli\.r6_journeys)"`, write the evidence files (journey transcripts), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-059. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-059. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(cli\.r6_journeys)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-059. Done when: All journeys pass offline with zero outbound connections. Evidence files: journey transcripts. Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T1)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```

<a id="r6-060"></a>

## R6-060 - Round 6 integration and reconciliation

- **Goal**: Full gate, evidence index, owner review, reconciliation of every Round 6 record; capped and local-model experiments reported as blocked or mock-only unless the owner approved them
- **Paper claims served**: cross-cutting (theme T1, Experiment harness and evidence flow)
- **Phase, kind, cost, predecessors**: Round 6 integration; build; offline; all R6 features
- **Files and area**: docs/round6/, .autonomy/
- **Preregistered hypothesis and analysis**: Behaviour: the round closes honestly. (build feature: the hypothesis is the acceptance behaviour).
- **Acceptance tests**: `ctest --preset windows-msvc-release -R "^(governance\.|docs\.)"`; Full gate green; every Round 6 record passed, blocked with an owner decision, or not_applicable with reason
- **Data and fixtures**: -
- **Null result**: Behaviour not achieved: A record is marked passed without its evidence.
- **Constraints**: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push.

### Spec Kit prompts

#### 1. /speckit-specify

```text
/speckit-specify R6-060 Round 6 integration and reconciliation. Goal: Full gate, evidence index, owner review, reconciliation of every Round 6 record; capped and local-model experiments reported as blocked or mock-only unless the owner approved them. Paper claims served (docs/lab/round6/inventory.md rows): cross-cutting (enables the experiments of theme T1); theme T1 (Experiment harness and evidence flow). Users: the person using MidiGenesis (CLI, MCP or GUI), agents using MCP tools, and experiment runners. Scope: files docs/round6/, .autonomy/; predecessors R6-002, R6-003, R6-004, R6-005, R6-006, R6-007, R6-008, R6-009, R6-010, R6-011, R6-012, R6-013, R6-014, R6-015, R6-016, R6-017, R6-018, R6-019, R6-020, R6-021, R6-022, R6-023, R6-024, R6-025, R6-026, R6-027, R6-028, R6-029, R6-030, R6-031, R6-032, R6-033, R6-034, R6-035, R6-036, R6-037, R6-038, R6-039, R6-040, R6-041, R6-042, R6-043, R6-044, R6-045, R6-046, R6-047, R6-048, R6-049, R6-050, R6-051, R6-052, R6-053, R6-054, R6-055, R6-056, R6-057, R6-058, R6-059. Constraints: Rules: no co-author or AI attribution anywhere; mg_core stays Qt-free; offline by default with zero outbound connections; no paid provider call without an owner cap and no silent provider fallback; `python -I` for every Python call; one scoped commit per completed task; no force push. Spec directory specs/r6-060-round-6-integration-and-reconciliation; bind first with `python -I scripts/speckit_feature.py <MG id>`.
```

#### 2. /speckit-clarify

```text
/speckit-clarify R6-060. Work autonomously and record these documented defaults in Clarifications: Q: Blocked capped arms? A: Stay blocked with the owner decision named; not failures. Q: Does this feature change offline behaviour or contact a provider? A: No outbound connection in tests; offline only. Resolve any further routine question with a documented default.
```

#### 3. /speckit-plan

```text
/speckit-plan R6-060. Architecture: Lead-only. Files: docs/round6/, .autonomy/. Qt-free core boundary: code under src/core, midi, theory, generators, analysis, evolution, export, mgl and workspace core stays in mg_core and never links Qt; Qt only in src/qt, gui and shell. Data and fixtures: -. Experiment design and analysis: No experiment in this feature; acceptance behaviour: Behaviour: the round closes honestly.
```

#### 4. /speckit-checklist

```text
/speckit-checklist R6-060. Domains: scientific validity (hypothesis or acceptance behaviour, falsifier, baselines and ablations named), measurement (each metric defined with unit and tolerance; metrics are diagnostics, no listening or participants), reproducibility (seeds, pinned binary sha256, compiler version, fixture manifest hash, byte-identical reruns), privacy and offline (zero outbound connections, no credentials or raw transcripts in evidence, no silent fallback). Evaluate every item right after generating it: tick only items really met, fix spec or plan for the rest, and reach 100% ticked before /speckit-analyze; the lead checks 0 unchecked at merge.
```

#### 5. /speckit-tasks

```text
/speckit-tasks R6-060. Test-first: write the failing tests governance.*, docs.* before the code, then implement in docs/round6/, .autonomy/, then evidence. Each task names its exact file; last tasks: run `ctest --preset windows-msvc-release -R "^(governance\.|docs\.)"`, write the evidence files (docs/round6/final-reconciliation.md), update status.
```

#### 6. /speckit-analyze

```text
/speckit-analyze R6-060. Cross-check spec, plan, tasks and checklists for coverage, terminology and conflicts with the constitution (Qt-free core, offline default, no attribution). Check every acceptance item maps to a named test. Fix every finding before implement.
```

#### 7. /speckit-implement

```text
/speckit-implement R6-060. Work only in your warm slot; build Release and the Qt-free core only, `-j 8` at below-normal priority: `cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8"` and the same for `windows-msvc-core-release`; no Debug core build; re-run `cmake --preset` after any CMake change; test with `ctest --preset windows-msvc-release -R "^(governance\.|docs\.)" -j 8` plus the core-release tests. One scoped commit, no co-author or AI attribution.
```

#### 8. /speckit-converge

```text
/speckit-converge R6-060. Done when: Full gate green; every Round 6 record passed, blocked with an owner decision, or not_applicable with reason. Evidence files: docs/round6/final-reconciliation.md. Feedback to the paper: Report to the research lead which inventory rows (cross-cutting (enables the experiments of theme T1)) the behaviour now closes. Null-result handling: a null or contrary result completes the feature exactly like a supporting one; record it, never re-run to change it, list deviations. Append unbuilt work as tasks, then update the ledger, `python -I scripts/feature_evidence.py` and `python scripts/ledger.py owner-review --write`.
```
