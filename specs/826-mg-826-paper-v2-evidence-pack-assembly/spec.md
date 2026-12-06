# Feature Specification: Paper v2 evidence pack assembly

**Feature Branch**: `feat/mg-807-826-evidence-pack` (group branch: MG-822, MG-807, MG-825, MG-826)

**Created**: 2026-12-06

**Status**: Draft (pre-build only: see "Run hold")

**Input**: User description: "MG-826 (R6-090): Paper v2 evidence pack assembly. One command assembles the Paper v2
evidence pack (generated Results v2 tables, the claim before/after table, a reproduce command and the shipped studio CLI
reference), without a human step (Peng 2011, doi:10.1126/science.1213847; Sandve et al. 2013,
doi:10.1371/journal.pcbi.1003285; Stodden et al. 2016, doi:10.1126/science.aah6168)." Theme T16 (autonomous evidence
pipeline); informs paper reasons C20-R3, C20-R4 and C20-R2; moves no claim reason. Scope and acceptance: ledger entry
MG-826 and docs/lab/round6/prompts.md#r6-090.

## Run hold

The release of record runs on the R6-230 evidence build (MG-769) after every experiment feature of the round has a
committed result, E26 (MG-825) last among them. Before that, this feature pre-builds only what needs no run of record:
the release assembly and the release check, exercised on planted run folders, planted result files and a planted
evidence-build record. The release of record (the committed `evidence-release/release-manifest.json` and `README.md` of
the round) waits for MG-769 and every listed predecessor.

## Clarifications

### Session 2026-12-06

Answers from docs/lab/round6/prompts.md#r6-090 (Q1-Q5), recorded without prompting.

- Q: Is the release published or tagged? → A: No: the release is committed files and a local bundle; tags, GitHub releases and uploads need separate owner authorisation (FR-010).
- Q: What happens when drift is found on release? → A: It is reported in the manifest; the release still completes, because fixing the paper is the research lead's step (FR-007).
- Q: Which predecessors does the release wait for? → A: Generated from the feature table: the pipeline tools plus every experiment feature, E26 (R6-087) last among them (Run hold).
- Q: How does the release relate to the round integration feature? → A: Integration reconciles the ledger and depends on this release; this feature changes no ledger record (Assumptions).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data (R6-220 corpus loader or stored responses) labelled with model and date; the mock arm is a pipeline check, never evidence (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One command assembles a complete evidence pack (Priority: P1)

The lead (or an agent scripting the pipeline) runs one command and gets the Paper v2 evidence pack: every registered
entry listed with its weight, claim family, raw p, Holm-adjusted p and its result or its `not_run` reason; the Results v2
tables; the claim before/after table with the round-level count; the lineage records; the shipped studio CLI reference;
the reproduce command; and a README.md that links them. No human step is needed between the command and the pack.

**Why this priority**: the pack is the Round 6 deliverable; the paper's evidence statements (C20-R2..R4) cite it.

**Independent Test**: `governance.r6_release_complete` assembles a release from a planted run folder and planted results
and finds every registered entry in the manifest exactly once, with the fields above, and a README that links the claim
table, the reproduce command and the CLI reference.

**Acceptance Scenarios**:

1. **Given** a completed pipeline run and the committed results, **When** the release is assembled, **Then** the release
   manifest lists every entry of the evidence registry exactly once with weight, family, raw p, Holm-adjusted p (when the
   entry is a contrast with a family), outcome or `not_run` reason, and whether the result was reused or re-run.
2. **Given** the assembled release, **Then** README.md links the claim table, the reproduce command and the CLI
   reference, and the manifest records the evidence source commit, preset, compiler version, the content and
   environment roots of the bundle, the E26 outcome, the reproduce outcome and the self-check and drift summaries.
3. **Given** a registered entry absent from the run, **Then** the release check reports it as missing by id (outcome
   `incomplete`) and the release is not complete.
4. **Given** a not_run or not_estimable member of a claim family, **Then** it enters its family's Holm with p = 1 and is
   named; the round-level count uses Holm across all registered primaries with a claim family.

---

### User Story 2 - The release verifies against its bundle and the frozen rules (Priority: P1)

The lead checks a release: the content root hash recorded in the manifest verifies against the bundle, the self-check
passed, and no reason is marked newly backed except by the frozen claim-table rules.

**Why this priority**: an evidence pack that cannot be verified does not support any reproducibility statement.

**Independent Test**: `governance.r6_release_verify` checks a planted release: intact gives `verified`; a changed bundle
byte, a manifest root that differs from the bundle, a failed self-check, or a claim table whose after status differs from
the one the frozen rules give each make the check fail naming the defect.

**Acceptance Scenarios**:

1. **Given** an intact release, **When** it is checked, **Then** the outcome is `verified`: the bundle verifies, its
   content root equals the manifest's, the self-check passed and every reason's after status equals the status the frozen
   rules give from the family table.
2. **Given** a bundle whose content was changed after assembly, **Then** the check names the hash that does not verify.
3. **Given** a claim table that marks a reason newly backed that the frozen rules do not back, **Then** the check names
   that reason.
4. **Given** drift between the manuscript and the rendered tables, or any claim status, **Then** they are reported in the
   manifest as findings for the research lead and never make the assembly or the check fail.

---

### User Story 3 - Committed results are reused only on the full reuse key (Priority: P1)

The assembly reuses a committed result only when its manifest matches the reuse key (entry sha256, evidence source
commit, preset, compiler full version, seeds, fixture-set hash, driving-tree commit, sha256 of scripts/experiments/**
and runner version) and re-runs it otherwise; a binary sha256 never decides reuse.

**Why this priority**: reusing a stale result would put evidence from another build into the paper.

**Independent Test**: `governance.r6_release_reuse` plants results: one matching the reuse key but with a different
binary sha256 is reused; one each with a different source commit, driving-tree commit, scripts sha256 and runner version
is re-run with the differing field named.

**Acceptance Scenarios**:

1. **Given** a committed result whose manifest matches the reuse key and differs only in binary sha256, **Then** it is
   reused and the manifest row says `reused`.
2. **Given** a committed result whose evidence source commit, driving-tree commit, scripts/experiments/** sha256 or
   runner version differs, **Then** it is re-run and the row says `re-run` with the differing field.
3. **Given** a result matching on binary sha256 alone, **Then** it is never reused.

### Edge Cases

- The pipeline run produces no bundle (an entry run failed or the self-check failed before the bundle): the assembly
  stops after recording the run, exits 0 with outcome `run_failed` and writes no release manifest.
- No evidence-build record yet (MG-769 pending): nothing is reused; the assembly states it and marks the release as not
  of record.
- An entry whose cost class is not offline: listed with `not_run` and its reason, never blocking the release.
- Optional extensions (for example an operator-authored arm) never appear in the manifest and never block the release.
- docs/lab/paper/ is read only: the assembly and the check leave it byte-identical.
- A malformed registry or unreadable input: the tool exits non-zero (5 or 3) with one diagnostic line; a completed
  assembly or check always exits 0 and states its verdict in the `outcome` field.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST assemble the evidence pack into docs/lab/engineering/rounds/round6/evidence-release/:
  release-manifest.json, tables/, claim-table.md (and .json), family-table.json, lineage/, cli.md, drift.json,
  citations.json and README.md, by
  running in order the pipeline (with reuse), the self-check, the bundle, lineage, the family and claim tables, the
  Results v2 tables, the reproduce check, the CLI reference, the drift check and the citation check; no human step.
- **FR-002**: The release manifest MUST list every entry of the evidence registry exactly once with: id, weight, family,
  raw p, Holm-adjusted p within its claim family and round-level Holm-adjusted p (both only for contrast entries with a
  claim family; otherwise null), outcome or `not_run` reason, and `reused` or
  `re-run`; plus evidence source commit, preset, compiler full version, content root, environment root, E26 outcome,
  reproduce outcome, self-check summary, drift summary and citation summary.
- **FR-003**: Holm MUST be computed per claim family over its preregistered members and once across all registered
  primaries with a claim family (round level); Holm's m is the preregistered number of members; a member that ended
  not_run, not_estimable or has no result counts with p = 1 and is named.
- **FR-004**: A committed result MUST be reused only when its manifest matches every field of the reuse key (FR-003 of
  MG-786: entry sha256, evidence source commit, preset, compiler full version, seeds, fixture-set hash, driving-tree
  commit, scripts/experiments/** sha256, runner version); the driving-tree commit matches when it is the driving tree's
  commit or an ancestor of it (MG-786 rule; any other commit re-runs the entry); binary sha256 MUST never be part of the key; any other
  difference re-runs the entry and names the field.
- **FR-005**: A release check MUST report `verified` only when: every registered entry is in the manifest exactly once;
  the bundle verifies; the manifest's content root equals the bundle's; the self-check passed; and every reason's after
  status equals the status the frozen claim-table rules give from the family table. Otherwise it reports each defect by
  name: `incomplete` (an entry missing or listed twice), `hash_mismatch` (the bundle does not verify or a recorded root
  or sha256 differs), `selfcheck_failed`, `claim_status_mismatch` (an after status or the round-level count differs from
  the frozen rules), `holm_mismatch` (an adjusted p differs from a recomputation over the committed results) and
  `reproduce_differs` (reproduce gave differs or wrong_build, or did not run for a release of record).
- **FR-006**: README.md MUST link the claim table, the reproduce command and the CLI reference, and name the evidence
  source commit and the content root.
- **FR-007**: Drift findings and claim statuses MUST be reported in the manifest and never fail the assembly or the
  check (Clarification Q2).
- **FR-008**: docs/lab/paper/ MUST stay byte-identical; outputs go only to evidence-release/ and out/.
- **FR-009**: Exit codes MUST be the studio classes only: 0 the command did its job (verdict in `outcome`), 2 usage,
  3 io, 5 validation; no new code.
- **FR-010**: Offline only: zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model
  and date (a mock arm is a pipeline check, never evidence); no publication, tag, GitHub release or upload (Clarification
  Q1); the product is reached only through the shipped studio CLI and the R6-002 runner.
- **FR-011**: A release assembled without the evidence-build record (MG-769 pending) or on a development binary tree
  MUST be marked `of_record: false` in its manifest and README.

### Key Entities

- **Release manifest**: the machine-readable index of the pack (build facts, roots, entry rows, summaries).
- **Entry row**: one registered entry: id, weight, family, raw p, adjusted p, outcome or not_run reason, reuse decision.
- **Reuse key**: the nine manifest fields that decide reuse.
- **Release check report**: outcome `verified` or the list of named defects.

## Success Criteria *(mandatory)*

- **SC-001**: On planted runs, 100% of registered entries appear in the manifest exactly once; a planted missing entry
  is named in 100% of cases.
- **SC-002**: On planted releases, each of the four planted defects (changed bundle, differing root, failed self-check,
  claim status outside the frozen rules) is detected and named; an intact release verifies.
- **SC-003**: 0 planted results are reused on a binary sha256 match alone; 4 of 4 planted key differences re-run.
- **SC-004**: docs/lab/paper/ is byte-identical before and after assembly in 100% of test runs.
- **SC-005**: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_release_complete|governance\.r6_release_verify|governance\.r6_release_reuse)"`
  gives Total Tests: 3 and all pass.

## Assumptions

- The pipeline (MG-786), journal (MG-789), self-check (MG-790), bundle (MG-791), clean room (MG-795), lineage (MG-796),
  claims (MG-820), tables (MG-821), reproduce (MG-823), drift (MG-824), CLI reference (MG-754) and citation check are
  the instruments; this feature adds the release assembly, the release manifest, README and the release check.
- Round 6 registers no optional entry.
- The release of record is assembled once, after every predecessor has a committed result.
- The round integration feature reconciles the ledger and depends on this release; this feature writes no ledger record.
