# Feature Specification: `mg_evidence cleanroom`: rebuild a commit in a detached worktree and compare (MG-953)

**Feature Branch**: `feat/mg-953-955-orchestration-2`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-953 (docs/lab/engineering/rounds/round7/round7-plan.md, group OB, Orchestration II):
port the evidence.py clean-room driver (`cleanroom`, `cleanroom_build`, `checkout_state`, `step`, `cleanroom_md` and
`cleanroom_main`, scripts/experiments/evidence.py:1346-1510) to the repository's evidence tool: a detached worktree of
a named commit, the record's configurations, no shared build outputs, the pipeline run inside it, then the bundle
compare of MG-910. Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md section 5: row O7, inputs 5.1,
record identity 5.3.

## Clarifications

### Session 2026-12-07

- Q: The evidence-build record stores the configure preset (`windows-msvc`) in `configurations.release.preset`, while evidence.py's clean room looks that value up as a build preset name, so a registered clean room would stop at configure once the record exists; does the port fix this? → A: No. The port keeps evidence.py's lookup exactly (the oracle), and the mismatch is reported to the lead as finding F1 with a proposed fix (read `named_as` as the build preset) that changes old and new together under a new MG id after the port (reversible lead decision; a fix inside the port would make old and new differ).
- Q: Which run-all driver runs inside the clean room? → A: In registered mode the clean room's own built `mg_evidence` (the target is added to the build list), so the commit's own driver runs as evidence.py runs the commit's own evidence.py; in development mode the calling `mg_evidence` executable, because development binaries need not include it. The executable path is never written into the report.
- Q: Does adding the `mg_evidence` target to the registered build change any record field? → A: No. The report keeps only step names and exit codes, not the build command, so the extra target is declared in the path map as a code-identity change with no record field.
- Q: How does the build run at below-normal priority on Linux? → A: Windows keeps evidence.py's `cmd /c start /belownormal /wait /b cmake --build ...` exactly; Linux uses `nice -n 10 cmake --build ...` behind a platform seam; runs of record stay Windows-only and the Windows bytes do not change.
- Q: How are the wall-clock run id and the report folder compared old vs new? → A: No clock option is added; the tests pass `--report-dir` so the report location is fixed, and the comparator declares the run-id timestamp segment of `worktree` (and of the default report folder name) volatile, before merge in the path map.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rebuild a commit in a clean room and compare its bundle (Priority: P1)

The evidence operator (the lead after the freeze, later the evidence.py thin wrapper of MG-964 and `reproduce` of
MG-954) names a commit and a reference bundle. The tool checks the commit out into a fresh detached worktree under
out/cleanroom, builds it with the presets of the evidence-build record (or, in development mode, uses the given
development binaries), runs every registered entry there, bundles the run, compares the new bundle with the
reference, removes the worktree and writes cleanroom-report.json and cleanroom-report.md. The verdict is the report's
outcome: identical, content_differs, invalid_bundle or cleanroom_failed (with the failed step).

**Why this priority**: the clean room is the evidence that the record rebuilds from its commit alone. A silent change
in which commit is checked out, which binaries run or what is compared alters that evidence (checklist section 5,
row O7).

**Independent Test**: on a planted git root (synthetic entries with stand-in analyses, development binaries), the old
clean room (evidence.py) and the new one (the evidence tool) are run against the same reference bundle; both report
identical, both remove their worktree, both leave the planted root's HEAD, branches, worktrees and status unchanged,
and the reports compare identical under `mg_evidence equiv` apart from the declared volatile fields.

**Acceptance Scenarios**:

1. **Given** a planted git root, development binaries and a reference bundle from a development run of the same
   commit, **When** the clean room runs with `--commit HEAD --dev-bin DIR`, **Then** the outcome is identical, mode is
   dev, commit is the full HEAD sha, `worktree_removed` is true and `main_checkout.unchanged` is true, as in evidence.py.
2. **Given** a commit that does not exist, **When** the clean room runs, **Then** the outcome is cleanroom_failed with
   failed_step worktree_add, only the report folder is left under out/cleanroom, and the report equals evidence.py's.
3. **Given** a reference bundle whose content differs by one byte from what the commit produces, **When** the clean room
   runs, **Then** the outcome is content_differs with the same path and first differing offset as evidence.py.
4. **Given** a step that fails inside the clean room (run-all exits non-zero, or no bundle is written), **When** the
   clean room finishes, **Then** the worktree is still removed and the report names the same failed step as
   evidence.py.

---

### User Story 2 - Compare two bundles without a rebuild (Priority: P1)

The operator compares two existing bundles: `cleanroom --reference A --candidate B`. The tool gives the compare-mode
report of evidence.py, through the bundle compare of MG-910, so the old command line keeps working when evidence.py
becomes a thin wrapper.

**Why this priority**: the compare verdict is row O7's required match (identical, or different with the same first
differing offset per file, environment fields listed apart); the existing CTests governance.r6_cleanroom_compare and
governance.r6_cleanroom_planted_diff drive this command line.

**Independent Test**: the three O7 bundle pairs (identical, one content byte, volatile fields only) built from the
MG-791 synthetic fixture run folder, compared by both tools; the reports (JSON and Markdown) are byte-identical.

**Acceptance Scenarios**:

1. **Given** an identical pair, **When** compared, **Then** the outcome is identical, as in evidence.py.
2. **Given** a pair that differs in one content byte, **When** compared, **Then** the outcome is content_differs with
   the same path and offset.
3. **Given** a pair that differs only in volatile fields (run-log text and timestamps, an informational binary hash),
   **When** compared, **Then** the outcome is identical and the environment differences list the same fields.
4. **Given** an edited (non-verifying) bundle, **When** compared, **Then** the outcome is invalid_bundle with the same
   mismatches.

---

### User Story 3 - Show equivalence before the Python driver is retired (Priority: P2)

Research checks at merge that the new clean room gives the same records as evidence.py on allowed inputs only: the
equivalence log, the path-map rows with the declared code-identity and volatile fields, and the clean-room part of the
orchestration section of the equivalence report.

**Why this priority**: evidence.py stays the oracle until the removal group makes it a thin wrapper (MG-964); without
the log the group is returned before merge.

**Independent Test**: the equivalence log lists each comparison with its input class (D, S or P), the per-field
verdict and the planted cases; a run naming the holdout, its backup, the sealed briefs or a registered-mode run on the
repository root is refused before any process starts.

**Acceptance Scenarios**:

1. **Given** the equivalence run, **When** the comparator reports, **Then** every compared field is identical or a
   declared 5.3 or volatile field, and the log names each input and its class.
2. **Given** a planted extra difference outside the declared fields, **When** the comparator runs, **Then** it reports
   it as different.

### Edge Cases

- Neither or both of `--candidate` and `--commit`, no `--reference`, or `--dev-bin` without `--commit`: usage exit 2
  with evidence.py's text.
- A missing reference or candidate bundle: io exit 3 (`bundle <name> missing` / `reference bundle <name> missing`).
- A bundle with no valid bundle-manifest.json: validation exit 5 (MG-910's verify text).
- The run id folder already exists (two runs in the same second): the suffix `-2`, `-3`, ... as evidence.py.
- No evidence-build record (MG-769 pending) in registered mode: the release preset defaults to
  `windows-msvc-release` and the targets to `midigenesis midigenesis_studio_core`, as evidence.py (optional keys,
  condition 10).
- The build preset is not in the commit's CMakePresets.json: step configure with exit code 5, outcome
  cleanroom_failed (evidence.py's record).
- The build leaves no `<first target>.exe` under a Release folder: step build_output with exit code 3.
- A step that cannot start or times out (7200 s; worktree add and remove 600 s): exit code -1 for that step, as
  evidence.py.
- The worktree cannot be removed by git: the folder is deleted, `git worktree prune` runs, and `worktree_removed` is
  true only when the folder is gone.
- Nothing ran (worktree add failed): the empty run-id folder is removed and only the report folder stays.
- Paths in the report are relative to the root or folder names only; a path outside the root is `<external>/<name>`.
- A `--root`, `--reference`, `--candidate`, `--dev-bin` or `--report-dir` path under out/r6-holdout or the holdout
  backup: refused before any process starts (MG-907 refusal rules).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence cleanroom --reference BUNDLE (--candidate BUNDLE | --commit REV [--dev-bin DIR])
  [--report-dir DIR] [--root DIR] [--json]` MUST accept evidence.py cleanroom's options with its usage rules and
  texts (an unknown option keeps exit 2 with the mg_evidence usage text, a declared text difference). The root defaults to the current directory (G1 convention for every root option; declared difference: evidence.py
  defaults to its own repository, so the thin wrapper of MG-964 passes `--root`).
- **FR-002**: Compare mode (`--candidate`) MUST give the report of MG-910's `bundle compare` with the extra keys of
  evidence.py's compare mode (mode compare, commit null, steps [], worktree null, worktree_removed null,
  main_checkout null), write cleanroom-report.json and cleanroom-report.md to `--report-dir` or
  `<root>/out/cleanroom/compare-report`, and print the JSON document.
- **FR-003**: Commit mode MUST resolve the commit (`rev-parse --verify --quiet REV^{commit}`), name the run
  `cleanroom-<UTC yyyymmddThhmmssZ>-<first 10 hex of the sha, or nocommit>` under `<root>/out/cleanroom` with
  evidence.py's collision suffix, record the main checkout state (HEAD, branch refnames, worktrees relative to the
  root, porcelain status) before and after, and add a detached worktree at `<run>/src`.
- **FR-004**: In registered mode (no `--dev-bin`) the tool MUST read the release configuration of the evidence-build
  record (MG-916), take the build preset and target list from it with evidence.py's defaults, find the configure
  preset in the commit's own CMakePresets.json, configure and build in the worktree only (below-normal priority,
  8 jobs, the commit's own build folder, no shared build output; targets: the record's list plus `mg_evidence`; on
  Linux `nice -n 10` replaces `start /belownormal`), and copy the Release folder of the first target to
  `<run>/bin/release`.
- **FR-005**: The pipeline run MUST be `mg_evidence run-all --root <run>/src --out <run>/run` with `--dev-bin DIR` or
  `--bin-root <run>/bin`, started as a child process through the process helper; in registered mode the clean room's
  own built `mg_evidence` runs it (copied to `<run>/driver/`, so `<run>/bin` holds exactly what evidence.py copies;
  no built mg_evidence is step build_output exit 3), in development mode the calling `mg_evidence` executable does (lead decision,
  declared in the path map). A missing `<run>/run/bundle.zip` after an exit 0 is step bundle with exit code 3.
- **FR-006**: The bundle comparison MUST be MG-910's `compare` (verify both, content differences with path, kind and
  first offset, environment differences with the differing fields, outcome identical, content_differs or
  invalid_bundle).
- **FR-007**: The worktree MUST be removed in every case (`git worktree remove --force`, then `git worktree prune`; on
  failure the folder is deleted and pruned again); the report MUST say `worktree_removed` and `main_checkout`
  {before, after, unchanged}; an empty run folder MUST be removed. Clean-room folders never overwrite another run.
- **FR-008**: The steps list MUST hold evidence.py's step names and exit codes in order (worktree_add, configure,
  build, build_output, run_all, bundle, compare, worktree_remove); the first non-zero step is `failed_step` and makes
  the outcome cleanroom_failed.
- **FR-009**: The report MUST carry evidence.py's schema midigenesis.r6.cleanroom_report.v1 with its default keys
  (failed_step null, invalid [], candidate null, content_differences [], environment_differences []), be written
  atomically with the pretty `ensure_ascii=False` form and a final newline, and cleanroom-report.md MUST be
  evidence.py's `cleanroom_md` text byte for byte. stdout is the same document; `--json` wraps it in the
  mg.evidence.cli/1 envelope with its schema under docs/cli/schema/.
- **FR-010**: Exit codes MUST be 0 when the command did its job (verdict in outcome, including cleanroom_failed and
  invalid_bundle), 2 usage, 3 io, 5 validation (a missing required key, FR-011, or a bundle with no valid manifest).
- **FR-004a**: The build-preset lookup MUST equal evidence.py's (the record's `preset` value matched against build
  preset names), even though the record writes a configure preset there (finding F1, Clarifications); the fix is a
  later feature that changes old and new together.
- **FR-011** (research condition 10): every key the clean room reads from another program's output MUST be classed
  required or optional from its emitter with a file:line citation in the contract. Optional keys keep evidence.py's
  default exactly: the record's `configurations.release.preset` (default `windows-msvc-release`) and `clis` (default
  `midigenesis`, `midigenesis_studio_core`) and the record itself (absent before MG-769); a build preset without
  `configurePreset` keeps the configure step record with exit code 5. Required: the bundle manifest's `content_root`
  (MG-910's census) and git's `rev-parse` sha. A missing required key MUST exit 5 naming the key and the file; in a run
  of record this means fix and rerun, never an exclusion. The equivalence report lists every old silent default
  (`read_json(...) or {}`, `.get("preset") or ...`, `.get("clis") or ...`, `git(...) or ""`) with its class.
- **FR-012** (research condition 5): every raise of evidence.py's cleanroom path MUST map to a matching outcome in the
  new tool: Fail(EXIT_USAGE) to exit 2 with the same text, Fail(EXIT_IO) to exit 3 with the same text, MG-910 verify's
  Fail(EXIT_VALIDATION) to exit 5, a step OSError or TimeoutExpired to that step's exit code -1, and any unexpected
  error inside the try block still to the finally part (worktree removed, report written) as evidence.py does.
- **FR-013**: The tool MUST stay Qt-free and network-free (the mg_evidence link guard), start git, cmake and run-all
  only through the existing process helper, and write root-relative paths or folder names only (no home-directory
  path).
- **FR-014**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): bundle pairs built from the MG-791
  synthetic fixture run folder and planted copies, and development-mode clean rooms on planted git roots with
  synthetic entries and stand-in analyses. Never a registered-mode clean room on the repository, never the holdout,
  its backup or the sealed briefs; any committed fixture that needs holdout path text carries the token `@HOLDOUT@`,
  replaced in a temporary copy at run time (MG-960 convention). Registered mode is exercised only for its failure
  records (missing record, preset not found) on a planted root with a synthetic record, stopping before any build.
  The comparison MUST be mechanical (`mg_evidence equiv`, MG-907). Only the volatile fields (the run-id timestamp in
  `worktree` and the report folder name) and the code-identity fields declared in the path map before merge may differ.
  The feature delivers the path-map rows (docs/lab/round6/experiments-path-map.md),
  specs/953-mg-953-mg-evidence-cleanroom/equivalence.md and the clean-room part of the orchestration section of the
  equivalence report (docs/lab/engineering/rounds/round7/equivalence/orchestration.md; MG-960 consolidates).
- **FR-015**: Verdict tests MUST print their OK line only on a full pass (or use FAIL_REGULAR_EXPRESSION), and each
  verdict test MUST include one planted failing-verdict case that it expects to fail. Tests that start the studio CLI
  (midigenesis_ws) MUST be registered only `if(TARGET midigenesis_ws)`, because the Qt-free core build lacks it.
- **FR-016**: evidence.py MUST stay unchanged as the oracle (MG-964 makes it a thin wrapper); governance.r6_cleanroom_compare
  and governance.r6_cleanroom_planted_diff MUST keep their names, labels, timeouts and pass expressions and gain a
  pass over the new tool; frozen.json, the files it pins and the deviation-log registration rows stay byte-identical.

### Key Entities

- **Clean-room report**: schema, mode (compare, dev, registered), commit, worktree, steps [{name, exit_code}],
  failed_step, reference {bundle, content_root}, candidate {bundle, content_root}, content_differences [{path, kind,
  offset?}], environment_differences [{path, fields}], invalid [{bundle, mismatches}], worktree_removed,
  main_checkout {before, after, unchanged}, outcome.
- **Checkout state**: head, branches, worktrees, status.
- **Run folder**: out/cleanroom/cleanroom-<stamp>-<sha10>[-n]/ with src (removed), bin and driver (registered mode), run; and the
  sibling report folder `<run>-report`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the three O7 bundle pairs and the invalid-bundle pair, the verdict and both report files are identical
  old vs new (4 of 4).
- **SC-002**: The development clean room on the planted git root reports identical for both tools, with the worktree
  removed and the main checkout unchanged, and the reports differ only in declared volatile fields (0 undeclared
  differences).
- **SC-003**: The planted failures (a commit that does not exist, a planted content byte in the reference, a run-all
  failure inside the clean room, a missing record and a preset not found on a synthetic registered root) give the same
  failed step or verdict and the same report old and new, 5 of 5, and the worktree is gone after each.
- **SC-004**: After every clean-room test, `git worktree list` of the planted root equals its value before the test
  (0 worktrees left behind).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_cleanroom|governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)$"`
  passes (3 of 3).

## Assumptions

- MG-910 (`bundle compare` and the bundle writer) and MG-950 (`run-all`) are on main before this feature implements;
  MG-951 and MG-952 come with MG-950 because run-all starts the entry runner.
- The planted git root reuses the MG-795 lifecycle plant (tests/r6/pipeline/cleanroom with the MG-786 pipeline plant,
  entry E81); the stand-in analysis calls no provider.
- Registered mode is never run to a build in tests; its build steps are ported line for line and checked by review and
  by the two planted failure records only (reversible lead decision: a real Release build of a commit inside a test
  would take tens of minutes and is what the freeze itself exercises).
- The run id uses the wall clock, as evidence.py; it is a volatile field and is declared so.
- Estimate: 2.0 h (plan value: about 350 lines of C++, one CMake test, one schema, a harness switch); under the 3 h
  split limit, so no split.
- When it can be implemented: after MG-910 (bundle compare, group G2) and MG-950 (run-all, with MG-951 and MG-952,
  group OA) are merged to main; the plan's schedule puts group OB in slot S3 on Tue Dec 8 from 10:36. Specify..analyze are done
  ahead (pipelined Spec Kit, schedule rule 2).
