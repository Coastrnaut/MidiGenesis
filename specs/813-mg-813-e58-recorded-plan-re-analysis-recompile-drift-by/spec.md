# Feature Specification: E58 recorded-plan re-analysis

**Feature Branch**: `feat/mg-772-816-experiment-prebuild`

**Created**: 2026-12-06

**Status**: Draft (pre-built before MG-769)

**Input**: MG-813 (R6-222), theme T31 (Recorded LLM plans); kind experiment; cost offline. Runs the preregistered entry
E58 (docs/lab/round6/experiments-r6.md#e58, entry sha256
`7e8132c4719d63fd41ad1f0639f4954f2f63ec2811d5e5ebe0258d8682aa5259`) unchanged. Informs paper reasons C20-R2, C01-R2,
C06-R1, C11-R1; moves no claim reason (evidence weight reanalysis, no family).

## Divergence note

Pre-built before MG-769 (schedule rule 1); pass needs the frozen-build run after MG-769, in bulk through MG-786.
Specify..implement run now and the named test passes on development fixtures (a simulated studio CLI, a synthetic
three-prompt recorded corpus shaped like the cell schema, and a planted root holding the real E58 entry run with the
slot's Release binaries; dry runs, never of record). The registered run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-58/result.md remain the only open task.

## Clarifications

### Session 2026-12-06

- Q: Is recompile drift expected, and how is it reported? → A: Expected for plans whose constructs a Round 6 feature changed; every mismatch is classified by a listed cause with the first differing event (`not_estimable: hash only` while the loader keeps only the recorded hash), and only unexplained mismatches are reported against C20-R2.
- Q: How is the LLM-sample share of the variance treated? → A: One recorded sample per cell: the two Claude cells per prompt differ in both sample and seed, so the LLM-sample component is reported only as a descriptive residual (the within-prompt between-plan share) and marked `not_estimable` as a separate quantity.
- Q: Which list of MGL constructs is counted? → A: Statement keywords from the R6-166 grammar export (docs/mgl/grammar/mgl-1.grammar.json `keywords`), not a hand list.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader) labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Recompile drift by cause (Priority: P1)

The agent runs E58 through the preregistered runner. Every accepted recorded plan (read through the recorded-plan
corpus loader, plan file checked against its cell's mgl_sha256) is realised on the evidence build with its recorded
cell seed and its SMF sha256 is compared with the recorded midi_sha256. Every mismatch is classified by the causes
frozen in E58: (a) CADENCE realisation (the plan has a CADENCE statement), (b) energy and density fix (the plan has
ENERGY or DENSITY), (c) export version-1 re-encoding, (d) another engine-version change; a mismatch with none of these
is unexplained.

**Why this priority**: this is the primary metric (count of unexplained mismatches).

**Independent Test**: `research.r6_e58`.

**Acceptance Scenarios**:

1. **Given** every accepted plan realises to its recorded midi_sha256, **When** the analysis runs, **Then** mismatches
   are 0, unexplained mismatches are 0 and the outcome is `support`.
2. **Given** a mismatching plan with a CADENCE statement, **When** the analysis runs, **Then** the mismatch is listed
   with cause (a) and the outcome stays `support`.
3. **Given** a mismatching plan with none of the listed constructs, **When** the analysis runs, **Then** it is listed
   as unexplained by plan and the outcome is `contrary`.
4. **Given** a checkout without the recorded sources, **When** E58 runs, **Then** the outcome is `not_estimable` with
   the missing sources listed; no cell is synthesised.

### User Story 2 - Constructs, repair funnel and seed variance (Priority: P2)

The research lead reads, per arm and with Claude and local tables side by side (never pooled or compared), which MGL
constructs the plans use, the repair funnel, and the split of metric and adherence variance into prompt and engine-seed
parts.

**Independent Test**: `research.r6_e58`.

**Acceptance Scenarios**:

1. **Given** the accepted plans, **When** the analysis runs, **Then** each grammar keyword of the grammar export has
   plans-using / plans per arm, and keywords no plan uses are listed.
2. **Given** all recorded cells (failed ones included), **When** the analysis runs, **Then** the funnel per arm counts
   cells, requests, repair turns, final status and accepted plans; failed cells are counted, never dropped.
3. **Given** each accepted plan re-realised with five seeds of the 20261203 family, **When** the analysis runs,
   **Then** per provider and metric the variance is split into between-prompt, within-prompt between-plan (residual,
   LLM sample and recorded seed confounded) and within-plan engine-seed shares, and the LLM-sample component is marked
   `not_estimable` as a separate quantity.

### Edge Cases

- A plan whose file sha256 differs from its cell is excluded by the loader and listed; every other cell stays in the
  funnel (intention to treat).
- A crash or timeout of a realisation is a pre-declared technical failure: excluded, counted and listed; the census is
  then incomplete and the outcome is `not_estimable`.
- A metric that is null for some seed of a plan leaves that plan out of that metric's variance split; the split states
  the number of plans it used.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E58 MUST run through the R6-002 runner with the frozen entry hash, reaching the product only through
  studio CLI commands with JSON output (`studio snapshot`, `studio metrics`, `studio adherence`), release configuration.
- **FR-002**: Recorded data only through the R6-220 corpus loader; units: every accepted recorded plan (cells graded
  bindable: status ok, plan present, sha256 equal) for parts 1, 2 and 4; every recorded cell of an LLM arm for part 3.
  Claude and local cells are never pooled or contrasted; every row carries its `recorded <model> <date>` label.
- **FR-003**: Part 1: realise each accepted plan with its cell seed (`studio snapshot --input PLAN --seed S --out
  F.mid`) and compare the SMF sha256 with the recorded midi_sha256. A mismatch's causes are every listed cause that
  applies: (a) the plan text has the word CADENCE; (b) the plan text has the word ENERGY or DENSITY (a word is an
  upper-case keyword token counted outside double-quoted string literals); (c) and (d)
  cannot be tested through the studio CLI and the loader on this build (no version-1 re-encoder; no recorded engine
  version in the loader's records) and are reported `not_estimable`; a mismatch with no applicable cause is
  unexplained.
- **FR-004**: Primary: count of unexplained mismatches (reported against C20-R2), beside the mismatch count per listed
  cause; every drift row lists plan, label, cause(s), both hashes and the first differing event where a recorded SMF is
  available (otherwise `not_estimable: hash only`).
- **FR-005**: Part 2: construct use per arm: for each keyword of the grammar export (docs/mgl/grammar/mgl-1.grammar.json
  `keywords`), the number of accepted plans whose text uses it as a word (same word rule as FR-003), over the arm's plans; keywords no plan uses
  are listed.
- **FR-006**: Part 3: repair funnel per arm from the cells: cells, requests (sum), repair turns (sum and per cell),
  final status counts, accepted plans.
- **FR-007**: Part 4: five engine seeds (the first five of the run's 20261203 family) per accepted plan; values: every
  metric of `studio metrics --mgl PLAN --seeds S` (the R6-005 report) and the adherence pass share of `studio adherence
  --plan PLAN --score SMF` (R6-007: passed fields over fields with a verdict). Per provider and metric: total variance
  of plan-seed values split into between-prompt, within-prompt between-plan residual and within-plan seed shares
  (point values, population variances): seed share = mean within-plan variance (weighted by values) / total; prompt
  share = variance of the prompt means (weighted by values) / total; residual share = 1 - seed - prompt share.
- **FR-008**: Outcome: `not_estimable` when the recorded sources are absent or an accepted plan's realisation is not
  observed; `contrary` when unexplained mismatches > 0 (named by plan); `support` otherwise. `null` is not used
  (census). `not_run` (wrong build, entry hash mismatch) is a blocker, never a result. `contrary` is the entry's "Back
  to the paper if contrary" disposition (the falsifier itself is not applicable to a re-analysis). Failed cells are never excluded (intention to treat); only sha256-mismatched plan files are, each listed.
- **FR-009**: Evidence: result.md, drift-causes.json, constructs.json, funnel.json and variance.json under
  docs/lab/engineering/rounds/round6/results/E-58/.
- **FR-010**: Exit codes follow the R6-061 table only; the verdict is in result.outcome. Offline only: no provider, no
  network, 0 USD; evidence holds no prompt or reply text, credentials or home-directory path.

### Key Entities

- **Accepted plan**: cell id, arm, provider, prompt, seed, label, plan file, mgl_sha256, midi_sha256.
- **Drift row**: plan, label, recorded and realised sha256, causes, first difference.
- **Construct table**: arm -> keyword -> plans using.
- **Funnel row**: arm, cells, requests, repairs, status counts, accepted.
- **Variance row**: provider, metric, total, between-prompt share, residual share, seed share, plans, prompts.

## Success Criteria *(mandatory)*

- **SC-001**: Every accepted plan is realised with its cell seed or listed in the coverage table.
- **SC-002**: 100% of planted unexplained mismatches are named and end `contrary`; planted explained ones do not.
- **SC-003**: 0 provider or network contacts in every run.
- **SC-004**: `research.r6_e58` passes.

## Assumptions

- The recorded midi_sha256 is the SMF the studio writes for the plan and cell seed (X8 found 183 of 183 identical on
  the pinned build through this path).
- Causes (c) and (d) are not testable on this build through the studio CLI and loader (reported as preregistration
  mismatches); unexplained therefore means "none of (a), (b)" and is reported with that limitation.
- The loader records only the recorded MIDI hash, not the file, so the first differing event is `not_estimable` unless
  a recorded SMF becomes readable through the loader.
- The entry cites the loader at scripts/r6/corpus/loader.py; the R6-220 loader now lives at scripts/experiments/corpus.py
  (folder renamed 2026-12-05); same loader, reported as a method note.
- No product change: mg_core stays Qt-free.
