# Feature Specification: E01 local determinism census and /fp ablation

**Feature Branch**: `feat/mg-772-816-experiment-prebuild`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-772 (R6-022), theme T6 (Reproducibility); kind experiment; cost offline. Runs the preregistered entry E01
(docs/lab/round6/experiments-r6.md#e01, entry sha256
`206e81e7d4cad3c4402fff8c6dfc4d6e92a607a6c1cac594f8ce65ee77ceedba`) unchanged. Informs paper reasons C20-R1, C03-R4,
C20-R3; moves no claim reason (evidence weight check, no family).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI and a planted root
holding the real E01 entry, run with the slot's Release binaries in every arm; dry runs, never of record). The
registered run on the R6-230 evidence build (release, core-release and fp-fast-probe trees) and its result
docs/lab/engineering/rounds/round6/results/E-01/result.md with the per-build hash tables remain the only open task.

## Why

Paper claim C20 says offline realisation is deterministic. So far one build was checked. E01 checks byte identity of
the realised MIDI across a repeat of the same build and across two build configurations of the one installed
toolchain on this machine, and reports whether the /fp:fast floating-point mode changes any byte.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-06

- Q: Is a second toolchain or machine part of the pass? → A: No. Pass = the local census (same-build repeat and the
  core-release build) plus the /fp ablation; a second toolchain or machine is an optional extension outside the pass
  (needs network, CI minutes or an install, so a separate owner decision).
- Q: Does the feature change a workflow? → A: No; no GitHub Actions job, no artefact download, no `gh` call.
- Q: How are results labelled? → A: Per build configuration and toolchain version; nothing is called cross-machine.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD; the mock arm is a pipeline check only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Census of byte identity across arms (Priority: P1)

The agent runs E01 through the preregistered runner. Every census item (each engine fixture and each of the 24 R6-004
songs, each with three seeds of the 20261203 family) is realised offline as a Standard MIDI File in every arm: the
release configuration twice (repeat), the core-release configuration (through the Qt-free studio host) and the
fp-fast-probe configuration. The SMF sha256 of every item is compared between arms and written as one hash table per
build configuration.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e01`.

**Acceptance Scenarios**:

1. **Given** every item realises to the same bytes in the release run, its repeat and the core-release run, **When**
   the analysis runs, **Then** both identity rates are 1.0 and the outcome is `support`, with the /fp:fast identity
   rate, the metric-value identity and the per-build hash tables reported.
2. **Given** one item whose bytes differ between release and core-release (or between release and its repeat),
   **When** the analysis runs, **Then** the outcome is `contrary` and the item is listed with its engine (track) and
   first differing event.
3. **Given** items whose bytes differ only under /fp:fast, **When** the analysis runs, **Then** the outcome is decided
   by the two identity rates only and the /fp:fast mismatches are listed as the ablation result.
4. **Given** a build without a configuration the entry names, or a realisation command missing from the catalog,
   **When** E01 runs, **Then** the outcome is `not_estimable` with the reason and a coverage table.

### User Story 2 - Environment perturbation red-team case RT-C20-1 (Priority: P2)

Every census item is also realised in the release arm under environment perturbations (another working directory,
extra environment variables, another locale setting, a single-processor thread setting and a path with spaces).

**Independent Test**: `research.r6_e01`.

**Acceptance Scenarios**:

1. **Given** no perturbation changes any SMF byte, **When** the analysis runs, **Then** RT-C20-1 is reported as not
   upheld with the number of perturbed realisations.
2. **Given** a perturbation that changes the bytes of one item, **When** the analysis runs, **Then** RT-C20-1 is
   reported as upheld by that single counterexample, naming the item and the perturbation.

### Edge Cases

- A crash (recorded exit code) or a timeout is a pre-declared technical failure: excluded, counted and listed; the
  census is then incomplete and the outcome is `not_estimable` (an incomplete census is reported as incomplete).
- The fp-fast-probe tree is missing: the /fp ablation is not estimable and is reported as such; the outcome still
  follows the two identity rates.
- Metric values that are unknown (null) are compared as null, never as 0.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E01 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output (`studio snapshot` to realise, `studio metrics` for metric values) of
  `midigenesis_ws` (release, fp-fast-probe) and `midigenesis_studio_core` (core-release).
- **FR-002**: Units: every engine fixture plus the 24 R6-004 songs, each with the first three seeds of the 20261203
  family; one realisation per unit and arm.
- **FR-003**: Primary: SMF sha256 identity rate release vs core-release. Secondaries: identity rate of the release
  repeat, identity rate release vs /fp:fast, metric-value identity release vs core-release, per-engine mismatch list. Metric values are diagnostics compared for
  identity only; nothing is a quality or listening judgement.
- **FR-004**: Outcome: `support` when both identity rates (release vs core-release, release vs repeat) are 1.0 (the
  entry's support predicate); `contrary` on any mismatch in either; `not_estimable` when a unit is not observed in
  those arms. `null` is not used (check: a census has no null branch). `not_run` (a runner refusal such as
  `freeze_mismatch` or `wrong_build`) does not complete the feature: it is reported as a blocker. No test, no
  interval, no p.
- **FR-005**: Each mismatch is classified by engine (the name of the first SMF track whose events differ) and first
  differing event (track index, event index and absolute tick of the first event that differs, with both events).
- **FR-006**: A hash table per build configuration (unit, kind, seed, SMF sha256) is written beside the result as
  docs/lab/engineering/rounds/round6/results/E-01/hashes-<configuration>.tsv, with the mismatch list as mismatches.json
  and the outcome in result.md.
- **FR-007**: RT-C20-1 is evaluated on every census item and reported upheld or not, with every counterexample.
- **FR-008**: Only pre-declared technical failures are excluded; each is counted and listed.
- **FR-009**: Offline only: no provider, no network, 0 USD; no GitHub Actions job, artefact download or `gh` call.
- **FR-011**: Exit codes follow the R6-061 table only (no new codes); the verdict is carried in result.outcome.
- **FR-012**: Evidence holds no credentials and no home-directory path (files are named relative to the repository).
- **FR-010**: Every hash table and result row is labelled with its build configuration and the toolchain version
  (compiler full version from `--version --json`); nothing is described as cross-machine.

### Key Entities

- **Unit**: kind (engine fixture or R6-004 song), file, seed.
- **Arm**: release, release repeat, core-release, fp-fast-probe, perturbation.
- **Hash table**: per configuration, unit and seed to SMF sha256.
- **E01 result**: outcome, primary identity rate, secondaries, mismatch list, RT-C20-1, coverage.

## Success Criteria *(mandatory)*

- **SC-001**: Every unit is realised in every arm or listed in the coverage table.
- **SC-002**: 100% of planted mismatches are named with engine and first differing event and end `contrary`.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e01` passes.

## Assumptions

- No product change: mg_core stays Qt-free; the core-release arm uses the existing Qt-free studio host.
- E01 reads no recorded LLM data. The R6-004 songs are LLM-written plans (Claude Code agent session, MG-659) and the
  result labels them so, as the fixture manifest's authorship statement requires.

- Engine fixtures (lead decision, reversible): the MGL engine-fixture corpus tests/fixtures/mgl/corpus/songs,
  tests/fixtures/mgl/corpus/exercises and tests/fixtures/mgl/genres (26 plans).
- The three seeds are the first three run seeds of the R6-004 manifest (20261203, 20261204, 20261205).
- `studio snapshot --input PLAN --seed S --out FILE.mid` realises the plan with that seed (the same bytes as
  `studio reproduce`); the analysis discovers the commands from the catalog.
