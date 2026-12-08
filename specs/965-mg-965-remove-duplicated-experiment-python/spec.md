# Feature Specification: Remove the duplicated experiment Python and add the script-size check (MG-965)

**Feature Branch**: `feat/mg-960-965-equivalence-removal`

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-965 Remove the duplicated experiment Python, take stats.py off the run path and add the
script-size check (group R, Round 7). Deletes smf.py, the moved parts of validity.py (theory, critique, paraphrase,
MG-716 helpers), freeze.py and corpus.py (thin calls remain where research scripts name the module), and every
duplicated clean, mde_at, one_sided and write copy; realise variants per entry stay until each entry's equivalence
shows identical output; stats.py stays as the parity oracle and leaves the run path; governance.r7_experiment_scripts
(each analysis.py 50-120 lines or named exemption, no private SMF/stats import, CLI via generated client);
governance.r7_thin_wrappers switches to enforce; E48 load_stored and hash-pinned files kept; theory_reference
untouched; README updated."

Sources: round7-plan.md MG-965; research's equivalence-checklist.md section 1 (conditions 1-10), section 2 (the
per-entry table, including E48's `load_stored` row: it "stays Python, unchanged by hash and listed in the
residual-Python list") and 5.3; the owner rules that old Python is removed only after its equivalence is proven, that
stats.py stays as the parity oracle (owner Q1 option A), and "dont touch the experiment regrestration" (2026-12-07).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A reader finds each piece of experiment logic in one place (Priority: P1)

A researcher or reviewer opens scripts/experiments/ and finds only short per-entry step scripts, the thin wrappers,
the stats.py parity oracle, theory_reference/, citations.py and the named residual Python. No SMF writer, MGL
rewriter, theory fixture generator, critique set, paraphrase audit, freeze parser or statistics implementation is
duplicated in Python next to its C++ port.

**Why this priority**: two copies of a computation can drift; a reviewer must know which one produced the record.

**Independent Test**: `governance.r7_experiment_scripts` and `governance.r7_thin_wrappers` (enforce) pass on the
repository and fail on planted copies.

**Acceptance Scenarios**:

1. **Given** the cleaned folder, **When** `governance.r7_experiment_scripts` runs, **Then** every eNN/analysis.py is
   50-120 physical lines (inclusive) or carries a named exemption with its reason, none imports smf, stats, validity,
   subprocess or a private SMF or statistics helper, and each calls the studio CLI through the generated client or the
   runner context.
2. **Given** a planted analysis.py that imports stats or defines its own `mde_at`, **When** the check runs, **Then**
   it fails naming the file and the rule.
3. **Given** the cleaned folder, **When** `governance.r7_thin_wrappers` runs in enforce mode, **Then** it passes;
   **Given** a planted logic site outside the allowed places, **Then** it fails (no longer report-only).

---

### User Story 2 - Every entry still gives the same result after removal (Priority: P1)

The person running an entry, the run-all pipeline or an entry test sees no change: every `research.r7_equiv_*` and
`research.r6_e*` test passes after the deletions, and statistics are reached only through `studio stats`.

**Why this priority**: removal must not change any recorded result.

**Independent Test**: the full set of entry tests and the parity test after removal.

**Acceptance Scenarios**:

1. **Given** the deletions, **When** every `research.r7_equiv_*` and `research.r6_e*` test runs, **Then** all pass.
2. **Given** validated_methods.json, **When** `governance.r6_stats_parity` runs, **Then** it covers every method id
   bound there and passes.
3. **Given** an entry whose `realise` variant differs from the shared command's output, **When** its equivalence log
   does not show identical output, **Then** its variant stays (as a flag of the shared command or as its own named
   exemption) and is not removed.

---

### User Story 3 - Registration and the paper's pins stay intact (Priority: P1)

The research lead checks that the registration and every hash pin are untouched: frozen.json, its pinned files,
multiplicity_registry.json, the prereg locks and any Python they pin, the deviation-log registration rows, and E48's
`load_stored` with the corpus loader it calls.

**Why this priority**: the owner rule "dont touch the experiment regrestration"; a changed pin invalidates the record.

**Independent Test**: a byte comparison of the protected files against the pre-removal revision, plus `mg_evidence
freeze check` (MG-914) passing.

**Acceptance Scenarios**:

1. **Given** the deletions, **When** the protected files are compared with the pre-removal revision, **Then** 0 bytes
   differ.
2. **Given** E48's `load_stored`, **When** it runs, **Then** it still imports corpus and stored_subset and its source
   hash is unchanged.

---

### Edge Cases

- A module that research scripts name (`import freeze`, `import corpus`): thin calls remain under the same names
  (constants such as RUNNER_VERSION, CONFIGURATIONS, EXPERIMENTS, RULES stay in freeze.py; corpus.py stays whole for E48), forwarding to the C++ command where one exists.
- A piece whose port is not merged or not proven at implement (for example a validity.py section without its studio
  command, or a `realise` variant without identical output): it stays with a named exemption (reason and owner) and
  the equivalence report says so; removal never runs ahead of the proof.
- tests importing smf.py, validity.py or corpus.py in process (tests/r6/e02, e41, e43, e44, e59, e64, tests/r6/corpus/*,
  tests/r6/mgl/taxonomy/fixture.py, tests/r6/e13/test_e13_loader_parity.py): converted, pointed at the `mg_evidence equiv
  export --old-rev` oracle export with a load-path-only diff, or the name stays as an exemption; no test deleted or
  weakened.
- stats.py: stays in the repository unchanged as the parity oracle; it leaves the run path (no analysis.py, wrapper or
  runner imports it); deleting it is a later, separate owner decision.
- theory_reference/: untouched (its own test forbids importing validity or stats and stays green).
- An analysis.py over 120 lines because of a residual part that research requires (a loop that picks its next call from
  an earlier result, a pinned behaviour of E03/E04/E29/E31/E52/E63): a named exemption with its reason, never a silent
  pass.

## Clarifications

### Session 2026-12-07

- Q: What exactly is deleted? -> A: smf.py (after MG-917's `studio smf` and the migrated entries replace every use);
  validity.py's theory fixture, version 2, check/manifest/definitions (MG-924..926), critique set (MG-927),
  paraphrase audit and MG-716 plan-field helpers (MG-928) sections, keeping the command-line names research scripts
  call as thin calls; freeze.py's parser, check, write and registry code (MG-914), keeping its constants and a thin
  `main` forwarding to `mg_evidence freeze`; corpus.py is NOT edited: research's E48 row pins `load_stored` with
  corpus.py and stored_subset "unchanged by hash", so the whole file stays byte-identical as a named exemption and only
  its callers of census, read and taxonomy move to `studio corpus` (MG-913) (conservative reading, reversible lead
  decision; deleting those sections is a later step once research confirms the pin covers `load_stored` alone); the duplicated `clean` (e02, e43, e44, e47, e51, e52), `mde_at` (e02, e03, e43), `one_sided`
  (e02, e43) and `write` (e02, e43, e48, e63) copies, replaced by the shared runner helpers (MG-909). The `realise`
  bodies in e01, e03, e17, e44, e58, e59, e63, e65 are removed per entry only when that entry's equivalence log shows
  identical output.
- Q: What is a named exemption here? -> A: a row `<file>|<name or *>|<reason>|<owner MG id>` in
  tests/governance/r7/experiment_scripts_exemptions.txt (size and import rules) or in MG-961's
  tests/governance/r7/thin_wrappers_retained.txt (logic sites); the reason is non-empty; E48 `load_stored` and
  corpus.py are listed with the research row as their reason.
- Q: How is `governance.r7_experiment_scripts` built? -> A: a cmake -P script (no Python, no build target, no network)
  that counts lines of each scripts/experiments/eNN/analysis.py, scans its import lines and definitions against the
  forbidden list (smf, stats, validity, private `def` of clean, mde_at, one_sided, write, SMF byte writers), checks
  that studio calls go through the generated client or the runner context, runs the same scan on planted copies
  (too long, imports stats, defines `mde_at`) that must fail, and prints `r7_experiment_scripts: OK (<n> scripts,
  <m> exemptions)` only on a clean pass; FAIL_REGULAR_EXPRESSION `(^|\n)FAIL ` (reversible lead decision).
- Q: How are the 50-120 lines counted? -> A: physical lines of the file as committed (LF line count, blank and comment
  lines included), the same count `wc -l` gives; the range is inclusive.
- Q: What counts as calling the CLI through the generated client? -> A: studio work goes through the runner context
  (`ctx.studio`, `ctx.mcp`, the MG-909 helpers `S`, `paired_test`, `one_sample_test`, `proportion_test`) or the
  generated `studio` client (`Client`, `api`); an analysis.py that imports `subprocess`, builds a path to a studio
  executable or opens `.mid` bytes itself fails the check unless exempted with a reason.
- Q: When may the removal start? -> A: after MG-963 and MG-964 are merged, MG-905 has re-bound every method and
  `governance.r6_stats_parity` covers every method id, and each section's port (MG-913, MG-914, MG-917, MG-924..928)
  is merged with a passing equivalence row; a section without these stays as a named exemption.
- Q: Is the feature small enough for one slot? -> A: about 3 h with the deletions already proven by the waves; if
  more than five sections lack proof at implement, the lead splits by module (reversible).

### Session 2026-12-08 (slot-1 group agent, reversible lead decisions)

- Q: When may the removal start? -> A: After MG-963 and MG-964 have removed their wrappers' logic and MG-962's removal
  gate holds; recording waits for the report's `complete`. Entries whose MG-962 row is `deviation` keep every old helper
  they still import until research rules on their deviation-log row (the report lists them: E03, E04, E07, E08, E13,
  E14, E15, E17, E31, E32, E39, E42, E43, E44, E48, E49, E50, E51, E52, E56, E57, E58, E60, E63, E64, E65); E06 keeps its
  helpers until MG-931 lands.
- Q: Are any scripts/experiments files pinned by the registration? -> A: frozen.json pins only the claim-table rules
  and multiplicity_registry.json by path (plus the entry hashes of experiments-r6.md, computed by freeze.py's parser);
  no Python file under scripts/experiments is pinned by hash. freeze.py stays untouched anyway (its parser computes the
  frozen entry hashes) and `freeze --check` must stay OK.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: smf.py MUST be deleted once no analysis, wrapper or test imports it (each use converted to `studio smf`
  or the oracle export).
- **FR-002**: The moved sections of validity.py and freeze.py MUST be deleted (corpus.py stays byte-identical, see
  Clarifications); names research scripts call
  stay as thin calls forwarding to the C++ command; freeze.py's constants stay byte-identical in value.
- **FR-003**: Every duplicated `clean`, `mde_at`, `one_sided` and `write` copy in eNN/analysis.py MUST be removed in
  favour of the shared helper; each `realise` variant MUST stay until its entry's equivalence log shows identical
  output.
- **FR-004**: No eNN/analysis.py, wrapper or runner MUST import stats.py; stats.py stays unchanged as the parity
  oracle; `governance.r6_stats_parity` MUST cover every method id in validated_methods.json.
- **FR-005**: `governance.r7_experiment_scripts` MUST pass on the repository and fail on each planted copy, printing
  its OK line only then, with FAIL_REGULAR_EXPRESSION set (OK-line rule).
- **FR-006**: `governance.r7_thin_wrappers` MUST run in enforce mode from this feature on and fail on a planted logic
  site; because MG-961 allows stats.py only until `governance.r6_stats_parity` covers every method, stats.py is added
  to tests/governance/r7/thin_wrappers_retained.txt in the same commit with the reason "parity oracle, owner Q1 option
  A", as are corpus.py (E48 pin) and the freeze constants.
- **FR-007**: The removal MUST follow proof: each deleted function has a passing equivalence row in
  equivalence-report.md and a path-map row; otherwise it stays as a named exemption.
- **FR-008 (condition 10)**: the equivalence log lists every old silent default (`.get(..., d)`, `(x or {})`) of the
  deleted Python with its class taken from the C++ emitter that replaced it (file:line); optional keys keep the old
  default exactly; a missing required key fails with exit 5 naming the key and the file; in a run of record that means
  fix and rerun, never exclusion.
- **FR-009 (condition 5)**: each raise of the deleted Python maps to the same technical_failure, refusal or usage record
  and exit code of the replacing command; the map is in the equivalence log.
- **FR-010**: Every in-process importer of a deleted name MUST be converted, pointed at the oracle export with a
  load-path-only diff, or keep the name as a named exemption, in the same commit; no test deleted or weakened.
- **FR-011 (registration)**: frozen.json, its pinned files, multiplicity_registry.json, evidence_registry.json, the
  prereg locks and any Python file pinned by hash, the deviation-log registration rows, E48's `load_stored` source
  and corpus.py with stored_subset MUST stay byte-identical (owner 2026-12-07: "dont touch the experiment
  regrestration"); `mg_evidence freeze check` passes.
- **FR-012**: theory_reference/ and citations.py MUST stay untouched.
- **FR-013 (inputs)**: all checks and comparisons use dev, synthetic and planted inputs only; never registered inputs,
  the holdout, its backup or out/; committed fixtures never name the holdout path.
- **FR-014 (build split)**: both governance checks need no build target, no Python and no network; the entry tests
  keep their own registration conditions.
- **FR-015**: scripts/experiments/README.md MUST describe the cleaned layout: what stays Python and why (step
  scripts, thin wrappers, stats.py oracle, theory_reference, citations.py, named residuals), and where each moved
  piece lives now.

### Key Entities

- **Deleted section**: module, functions, replacing command, owner feature, equivalence row, path-map row.
- **Thin call**: module, name kept, command it forwards to.
- **Named exemption**: file, name, reason, owner feature.
- **Planted copy**: rule it breaks, expected failure line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of `research.r7_equiv_*` and `research.r6_e*` tests pass after the removal.
- **SC-002**: 0 statistics implementations, SMF writers or MGL rewriters remain in scripts/experiments outside
  stats.py, theory_reference/ and named exemptions.
- **SC-003**: 100% of eNN/analysis.py files are within 50-120 lines or carry a named exemption; 0 import stats.py.
- **SC-004**: `governance.r6_stats_parity` covers 100% of the method ids in validated_methods.json.
- **SC-005**: 0 bytes change in the protected files of FR-011.
- **SC-006**: each planted copy (at least 3 for the script check, 1 for the thin-wrapper check) fails.

## Assumptions

- MG-905, MG-913, MG-914, MG-917, MG-924..MG-928, MG-930..MG-949 (waves), MG-961, MG-962 (report `complete`), MG-963 and MG-964 are merged
  before implement.
- The size range 50-120 applies to eNN/analysis.py only, not to the wrappers or the oracle.
- The harness groups may convert some importers first; whichever lands first, FR-010 holds.
