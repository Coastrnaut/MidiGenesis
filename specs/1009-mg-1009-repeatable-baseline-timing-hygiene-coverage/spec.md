# Feature Specification: Repeatable baseline, timing hygiene and coverage denominator

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder
`specs/1009-mg-1009-repeatable-baseline-timing-hygiene-coverage`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1009 (Round 8, handle F06-a, group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; acceptance R8F06-AC01, AC02 and AC03 (round8-master-plan.md
section 6, "F06 acceptance references"). Files: a new `timing-summary` and `coverage-denominator` command of the
repository checker (`tools/repo_check/checks/timing_summary.cpp`, new), tests under `tests/governance/r8/baseline_*`.
Shared file S1 (`tools/repo_check/CMakeLists.txt`, `tests/governance/r8/`) is append-only. Predecessors MG-1005 (test
census), MG-1007 (capability catalog, the coverage denominator's input) and MG-1008 (timing sample manifest
`mg.timing_sample/1`, the timing summary's input).

**Timing samples: after the window.** No timing sample of the product is taken before the paid window closes (Sat
Dec 12 23:59 EST); later samples are taken only in a quiet window. This feature ships the summary and comparison and
proves them on planted sample manifests. The repeatable-baseline and coverage parts measure no time and run now on
development input only.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default.

- Q: Which seeds and options do the five development cases use? → A: Seed 2026 for every case, the presets
  `lofi_hiphop`, `pop`, `rnb`, `rock` and `trap`, no other option (`generate --preset P --seed 2026 --out F`); case id
  is the preset name.
- Q: Where is the baseline record kept, and is it committed? → A: The check writes it to its own build-tree output
  folder; no record is committed by this feature. A record of the frozen build is taken later (after the paid window)
  by the same check; two records are compared with the check's compare mode (`MODE=compare A=<record> B=<record>`).
- Q: How does a comparison get its two sides in the timing summary? → A: `timing-summary --manifest FILE...` summarises;
  `--baseline FILE... --candidate FILE...` (both repeatable, at least one each) compares, and the summary of each side is
  written too. Outputs: `summary.tsv`, `excluded.tsv` and, when comparing, `compare.tsv`, each with a schema line.
- Q: How are CTest result states mapped in the coverage denominator? → A: A test case with a `failure` or `error`
  child, or status `fail`, is `failed`; one with a `skipped` child or status `notrun` or `disabled` is `skipped`; any
  other listed case is `passed`; a catalog test absent from the result file is `not run`. Executed = passed + failed.
- Q: How are medians and ratios printed? → A: Seconds with three decimals as read; ratio = candidate median / baseline
  median with three decimals; a zero baseline median prints `n/a` instead of a ratio.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Repeatable musical baseline (Priority: P1)

A build engineer needs proof that one build, given the same development brief, preset and seed, produces the same
song twice, so later refactoring can be checked against a fixed baseline. The engineer runs the baseline check: it
generates each development case twice offline, compares the two files byte for byte and compares their musical
events as read by the independent file-format reader (not the product's own reader), and writes one baseline record
naming the build it came from. A mismatch is recorded, never hidden. Two records from different builds are never
claimed equal.

**Why this priority**: R8F06-AC01 is the reference every later Round 8 move is checked against; without it there is
no baseline to preserve.

**Independent Test**: Run the baseline check against the built command-line tool: each of the five development cases
reports `match` for bytes and events, and the record names the build identity. Comparing the record with a planted
record from a different build is refused; comparing it with a planted record with one changed hash reports that case
as a mismatch.

**Acceptance Scenarios**:

1. **Given** a built command-line tool and the five development cases (lo-fi hip-hop, pop, R&B, rock and trap genre
   presets with fixed seeds), **When** the baseline check runs, **Then** every case is generated twice offline, both
   the file hash and the event hash agree for each case, and the record lists per case the preset, seed, file
   SHA-256, event SHA-256 and `match`.
2. **Given** a baseline record, **When** it is compared with a record whose build identity differs, **Then** the
   comparison is refused with `different build: not compared` and no case is called equal.
3. **Given** two records of the same build in which one case's event hash differs, **When** they are compared,
   **Then** that case is reported `mismatch` with both hashes and the comparison exits non-zero.
4. **Given** a generation run that fails or produces no file, **When** the baseline check runs, **Then** the case is
   recorded `failed` (not skipped) and the check exits non-zero.

---

### User Story 2 - Timing summary with hygiene rules (Priority: P1)

A build engineer collects timing sample manifests (from the MG-1008 runner) and needs medians, ranges and the raw
values per build situation, without ever mixing samples taken on different machines, with different settings, under
competing load, from stale edits or from failed steps. The engineer runs the timing summary over the manifests and,
when comparing a baseline with a candidate, gets a refusal instead of a number when the two sides are not comparable.

**Why this priority**: R8F06-AC02 and R8F28-AC01 require comparable raw samples; a summary that silently mixes
hosts or loads would produce false speed claims.

**Independent Test**: Run the summary over planted manifests: groups show sample count, median, minimum, maximum and
every raw value; a manifest marked not comparable, a stale edit sample and a failed sample are listed as excluded with
their reason; a comparison across two hosts or two test sets is refused.

**Acceptance Scenarios**:

1. **Given** comparable planted manifests with three clean and five warm samples on one host, **When** the summary
   runs, **Then** it reports one group per (host, preset, configuration, jobs, kind, step) with count, median,
   minimum, maximum and the raw values in input order, and clean and warm samples are never in the same group.
2. **Given** a manifest marked not comparable, **When** the summary runs, **Then** its samples are excluded and each
   exclusion names the manifest and the manifest's not-comparable reasons.
3. **Given** a stale edit sample or a sample whose step failed, **When** the summary runs, **Then** it is excluded
   with `stale` or `failed (exit N)` and is not counted in any median.
4. **Given** a baseline set and a candidate set from different hosts (or different preset, configuration or jobs, or
   for list and test kinds different test sets), **When** they are compared, **Then** the comparison is refused with
   the differing field named and no ratio is printed.
5. **Given** a comparable baseline and candidate group with fewer than three clean or fewer than five warm samples on
   either side, **When** they are compared, **Then** the ratio is printed but marked `insufficient samples`.

---

### User Story 3 - Coverage denominator (Priority: P2)

A build engineer needs to know, per capability and for the critical tests, how many registered tests actually ran,
passed, failed, were skipped or did not run at all in a test run, so that a speed-up can never be claimed by silently
running fewer tests. The engineer runs the coverage denominator over the capability catalog (MG-1007) and the test
run's result file, plus a map of mutation groups to the tests meant to catch them.

**Why this priority**: R8F06-AC03's negative rule (unexecuted or skipped tests counted explicitly) protects every
later Round 8 speed claim; measured branch coverage and planted-fault runs build on it later (F24).

**Independent Test**: Run the denominator over a planted catalog, a planted result file and a planted mutation map:
every registered test is counted in exactly one of passed, failed, skipped or not run; critical tests are counted
separately; a test in the results but not in the catalog and a mutation group whose catching test is missing are
defects.

**Acceptance Scenarios**:

1. **Given** a catalog and a result file for one configuration and platform, **When** the denominator runs, **Then**
   for each capability and in total it reports registered, executed, passed, failed, skipped and not run, and
   registered equals passed + failed + skipped + not run.
2. **Given** a catalog test missing from the result file, **When** the denominator runs, **Then** it is counted
   `not run` and listed by name; it is never counted as passed.
3. **Given** a test in the result file that the catalog does not list, **When** the denominator runs, **Then** it is
   reported as a defect `uncatalogued test <name>` and the command exits 1.
4. **Given** a mutation map, **When** the denominator runs, **Then** each group is reported with its catching tests and
   their outcomes; a group is `covered` only when at least one catching test passed, `not covered` otherwise, and a
   group naming a test the catalog does not list is a defect.
5. **Given** critical tests in the catalog, **When** the denominator runs, **Then** the critical counts are reported
   separately and any critical test that failed, was skipped or did not run is listed by name.

---

### Edge Cases

- A manifest that is not valid JSON, has another schema, or lacks a required field is an input error (exit 2), naming
  the file; the summary never guesses.
- A sample with a null `seconds` or a null exit code (step not run, timeout) is excluded as `failed (exit null)`.
- A group left with zero included samples after exclusions is reported with count 0 and no median.
- A sample manifest with `competing.state` `unknown` is already not comparable (MG-1008) and is therefore excluded.
- An even number of samples takes the mean of the two middle values as the median.
- The same manifest given twice is refused (exit 2), because duplicates would weight one run twice.
- A result file with a test listed twice keeps the worst outcome (failed over skipped over passed) and reports
  `duplicate result <name>`.
- An empty result file (no test cases) counts every catalog test as not run; the command still exits 0 if nothing is
  uncatalogued, because the counts are the finding.
- A catalog row marked `needs_review` is still counted; the denominator does not sign off review rows (Q-R8-2).
- A baseline case where the event dump itself fails to read the file is `failed (unreadable)`.
- The baseline check refuses to run when the command-line tool does not report a build identity.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repeatable-baseline check MUST generate each development case twice with the same built tool,
  preset, seed and options, fully offline (no provider, no network, no paid call).
- **FR-002**: The development cases MUST be the five development genre presets (lo-fi hip-hop, pop, R&B, rock, trap)
  with seed 2026 (presets `lofi_hiphop`, `pop`, `rnb`, `rock`, `trap`); no holdout material and no registered
  experiment input is read.
- **FR-003**: For each case the check MUST compare the two files' SHA-256 and the SHA-256 of their event dumps from
  the independent file-format reader (MG-861 oracle), and record `match`, `mismatch` or `failed`.
- **FR-004**: The baseline record (schema `mg.repeatable_baseline/1`) MUST name the build identity: the tool's
  `--version --json` provenance line and the SHA-256 of the tool binary.
- **FR-005**: Comparing two baseline records (the check's compare mode) MUST refuse with `different build: not compared` when the build
  identities differ, and MUST report each case whose file or event hash differs as `mismatch` with both values.
- **FR-006**: The timing summary MUST read MG-1008 sample manifests (schema `mg.timing_sample/1`) only and refuse
  other schemas, invalid JSON, missing required fields and duplicate inputs (exit 2).
- **FR-007**: The timing summary MUST group included samples by host id, preset, configuration, jobs, kind and step,
  and report per group the count, median, minimum, maximum and every raw value in input order.
- **FR-008**: The timing summary MUST exclude, and list with a reason, every sample from a manifest that is not
  comparable (`not comparable: <reasons>`), every stale sample (`stale`) and every sample with a non-zero or null
  exit code (`failed (exit N)`).
- **FR-009**: A comparison of a baseline set and a candidate set MUST be refused, naming the differing field, when
  host id, preset, configuration or jobs differ, or for kinds `list` and `test` when the test-set count or hash
  differs. A refused comparison exits 1 (the summaries are still written), so a refusal can never be read as a pass.
  A group present on only one side is reported `only in baseline` or `only in candidate` with no ratio.
- **FR-010**: A permitted comparison MUST print per group both medians, the candidate/baseline median ratio and
  mark it `insufficient samples` when either side has fewer than 3 clean or fewer than 5 warm samples (other kinds:
  fewer than 3). Seconds and ratios print with three decimals; a zero baseline median prints `n/a`.
- **FR-011**: The coverage denominator MUST read the MG-1007 catalog (schema `mg.capability_catalog/1`) for one named
  configuration and platform and one CTest JUnit result file, and count every catalog test in exactly one of passed,
  failed, skipped or not run, per capability and in total: a `failure`/`error` child or status `fail` is failed, a
  `skipped` child or status `notrun`/`disabled` is skipped, another listed case is passed, and a catalog test absent
  from the result file is not run; executed = passed + failed.
- **FR-012**: The coverage denominator MUST count critical tests separately and list every critical test that did
  not pass.
- **FR-013**: The coverage denominator MUST report a test in the result file that the catalog does not list as a
  defect (exit 1).
- **FR-014**: The coverage denominator MUST read an optional mutation map (schema `mg.mutation_map/1`: group and
  catching tests) and report each group `covered` (at least one catching test passed) or `not covered`; a catching
  test missing from the catalog is a defect.
- **FR-015**: Measured line and branch coverage and planted-fault (mutant) runs MUST be stated as deferred to F24
  (R8F24) in the denominator's output; this feature does not claim them.
- **FR-016**: All three tools MUST write their results to a named output folder as tab-separated files with a schema
  line, deterministic ordering and no absolute checkout path or host name.
- **FR-017**: The timing summary MUST NOT be run on product samples during the paid window; its tests use planted
  manifests only.

### Key Entities

- **Baseline record** (`mg.repeatable_baseline/1`): build identity (version provenance, binary SHA-256) and one row
  per case: case id, preset, seed, file SHA-256 (run 1, run 2), event SHA-256 (run 1, run 2), status.
- **Timing group**: host id, preset, configuration, jobs, kind, step; included raw values; count, median, min, max.
- **Exclusion**: manifest label, step, reason.
- **Comparison row**: group key, baseline and candidate medians, ratio, flag (`insufficient samples` or empty) or a
  refusal naming the differing field.
- **Denominator row**: capability (or `TOTAL`, `CRITICAL`), registered, executed, passed, failed, skipped, not run.
- **Mutation group**: group id, catching tests, status `covered` or `not covered`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All five development cases report matching file and event hashes across the two runs of one build, and
  a planted different-build record is refused in 100% of comparisons.
- **SC-002**: On the planted manifests, 100% of not-comparable, stale and failed samples are excluded with a reason and
  0 of them enter a median.
- **SC-003**: 100% of planted cross-host, cross-setting and cross-test-set comparisons are refused and print no ratio.
- **SC-004**: For the planted catalog and results, passed + failed + skipped + not run equals registered for every
  capability and in total, and every not-run test is listed by name.
- **SC-005**: Every planted uncatalogued test and every mutation group with an unknown catching test is reported as a
  defect.
- **SC-006**: Running each tool twice on the same input gives byte-identical output files.

## Assumptions

- The MG-1008 manifest fields (`host_id`, `preset`, `configuration`, `jobs`, `comparable`, `not_comparable_reasons`,
  `test_set`, `samples[].kind/step/seconds/exit_code/stale`) are the contract; this feature does not change them.
- The capability catalog's `critical` column is `yes` or `no` and its rows carry config and platform (MG-1007).
- CTest's JUnit output (`ctest --output-junit`) marks each test case run, failed (a `failure` child) or skipped (a
  `skipped` child, including disabled and not-run tests); this is the only result format read.
- No mutation map exists in the repository yet; the planted map proves the format, and real groups come with F24.
- Timing samples of the product, the comparison of record and DAW/cost baselines (MG-1010) come later.
