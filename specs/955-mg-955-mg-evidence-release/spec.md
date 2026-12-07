# Feature Specification: `mg_evidence release assemble/check`: the release manifest and README (MG-955)

**Feature Branch**: `feat/mg-953-955-orchestration-2`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-955 (docs/lab/engineering/rounds/round7/round7-plan.md, group OB, Orchestration II):
port evidence.py release assemble and check (`captured`, `studio_program`, `table_list`, `release_rows`, `readme_md`,
`release_assemble`, `release_check` and `release_main`, scripts/experiments/evidence.py:2660-2991) to the repository's
evidence tool. No tag, upload or release is made (owner release hold). Acceptance is research's
docs/lab/paper/v2/equivalence-checklist.md section 5: row O8, inputs 5.1, record identity 5.3.

## Clarifications

### Session 2026-12-07

- Q: Does assemble run its steps inside its own process or as child processes? → A: run-all runs as a child `mg_evidence run-all` (MG-950's driver isolation); verify, claims, tables, lineage, reproduce, the CLI reference and drift run in-process as library calls with their exit code, document and last error line captured exactly as evidence.py's `captured`; reproduce itself starts run-all as its own child; citations stays a child Python process.
- Q: Which interpreter runs the citation tool, and is it recorded? → A: `--python EXE`, else MG_EVIDENCE_PYTHON, else `python` on PATH (MG-950's rule); the path is never written into the manifest; an interpreter that cannot start gives the not_run citations block with the start error, the shape evidence.py gives an OSError.
- Q: How is the CLI reference written once evidence.py's cli-reference command is retired? → A: Through MG-916's catalog page target with the found studio program; the step keeps the name `cli-reference`, writes the same cli.md bytes and copies it into the release as evidence.py does.
- Q: Which manifest fields carry the wall-clock work-folder stamp? → A: Only `run.folder` and `bundle.path` when the pipeline ran inside the work folder (`--bin-root` or `--dev-bin`), and step errors that name it; they are declared volatile. The equivalence comparison assembles both tools from the same `--run` folder, where no stamp appears.
- Q: Does assemble ever stage, commit, tag or publish what it writes? → A: Never; it writes files only. The lead reviews and commits the release by hand, and tags and releases stay held by the owner.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Assemble the evidence pack from one run (Priority: P1)

The evidence operator (the lead after the runs of record, later the evidence.py thin wrapper of MG-964) assembles the
Paper v2 evidence pack: given a finished run folder (or binaries to run every entry first), the tool verifies the
bundle, computes the family and claim tables, renders the Results v2 tables and their lineage, runs reproduce, writes
the studio CLI reference, checks the manuscript for drift, runs the citation check, and writes release-manifest.json
and README.md. The verdict is the manifest's outcome: assembled, assembled_with_findings or run_failed.

**Why this priority**: the release manifest is what the paper cites as the evidence pack; a silent change in a row, a
hash or a step result changes what the paper claims (checklist section 5, row O8).

**Independent Test**: on the MG-826 planted root (entries E81 and E82 run on the development binaries recorded as a
synthetic evidence build, E86 a not_run member, a planted manuscript, no citation inputs), both tools assemble from
the same run folder into separate output folders; release-manifest.json and README.md are byte-identical apart from
the declared fields, and every listed output file has the same sha256.

**Acceptance Scenarios**:

1. **Given** the planted root and its run folder, **When** `release assemble --run RUN --out OUT` runs with each tool,
   **Then** the manifest and README are byte-identical old vs new (apart from declared fields), the entry rows follow
   registry order, E86 is not_run with its reason, and of_record is false.
2. **Given** a run folder without summary.json or without a bundle, **When** assemble runs, **Then** the outcome is
   run_failed with evidence.py's reason, as in evidence.py.
3. **Given** `--run` together with `--dev-bin`, or none of `--bin-root`, `--dev-bin` and `--run`, **When** assemble runs,
   **Then** exit 2 with evidence.py's text; **Given** an `--out` under docs/lab/paper, **Then** exit 2.
4. **Given** a step that fails (for example the drift check finds drift, or citations has no inputs), **When** assemble
   runs, **Then** the step is recorded with its exit, outcome and scrubbed error exactly as evidence.py, and the outcome
   is assembled_with_findings.

---

### User Story 2 - Check an assembled release (Priority: P1)

A reviewer checks an assembled release: every registered entry listed once, the bundle hash and roots, every output
file's hash, the self-check, the claim statuses and Holm values recomputed under the frozen rules, and the reproduce
result. The verdict is verified or defects with codes.

**Why this priority**: row O8's planted cases are exactly the check's failures (a missing file and an altered file).

**Independent Test**: on copies of the assembled release with one output file removed and one altered, both tools
give the same defects (code and detail) in the same order.

**Acceptance Scenarios**:

1. **Given** an untouched release, **When** check runs, **Then** the outcome is verified (or the same defects as
   evidence.py, such as selfcheck_failed on a development assembly).
2. **Given** a release with one listed output file missing, **When** check runs, **Then** a hash_mismatch defect names
   that file, as in evidence.py.
3. **Given** a release with one output file altered by one byte, **When** check runs, **Then** the same hash_mismatch
   defect, as in evidence.py.
4. **Given** a manifest missing an entry, a manifest listing an unregistered entry, a bundle whose hash differs, and a
   claim table whose status differs from the frozen rules, **When** check runs, **Then** incomplete, hash_mismatch and
   claim_status_mismatch defects as in evidence.py.

---

### User Story 3 - Show equivalence before the Python driver is retired (Priority: P2)

Research checks at merge that the new release commands give the same records as evidence.py on allowed inputs only.

**Why this priority**: evidence.py stays the oracle until MG-964; without the log the group is returned before merge.

**Independent Test**: the equivalence log lists each comparison with its input class (S or P) and the per-field
verdict; a planted extra difference outside the declared fields is reported as different.

**Acceptance Scenarios**:

1. **Given** the equivalence run, **When** the comparator reports, **Then** every compared field is identical or a
   declared 5.3 field, and the log names each input and its class.
2. **Given** a planted extra difference, **When** the comparator runs, **Then** it reports it as different.

### Edge Cases

- `assemble` needs exactly one of `--bin-root`, `--dev-bin` and `--run` (exit 2, evidence.py's text). `--out` equal to
  or under docs/lab/paper: exit 2 "release never writes under docs/lab/paper/".
- `--run` folder missing: exit 3 "run folder <name> missing". Malformed registry: exit 5 (MG-908's texts).
- No studio program found (no `--studio`, none in the build folders): the cli-reference step is recorded with its
  failure, as evidence.py (`--program none`).
- No build given for reproduce (`--reproduce-build` or `--bin-root`): reproduce recorded not_run with evidence.py's
  reason.
- The citation tool fails, times out (900 s) or prints no JSON: the citations block is not_run with the reason and exit.
- `--out` defaults to the committed evidence release folder; the commit is never made by the tool.
- `check`: the release manifest missing or unreadable: exit 3; the bundle missing: exit 3; a bundle that is not a zip:
  a hash_mismatch defect "bundle does not verify", as evidence.py.
- of_record is true only for `--bin-root` with a registered-mode summary and an evidence-build record; then re-run
  results replace the committed results before the claims are computed, as evidence.py.
- Paths in the manifest are root-relative (the root is scrubbed to `<root>` in error texts); no home-directory path.
- Any path option under out/r6-holdout, the holdout backup or a registered fixture set: refused with exit 2 before any step starts.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence release assemble [--root DIR] [--out DIR] [--registry FILE] (--bin-root DIR | --dev-bin DIR |
  --run DIR) [--reproduce-build DIR] [--manuscript FILE] [--studio EXE] [--python EXE] [--json]` and `mg_evidence
  release check [--root DIR] [--release DIR] [--bundle FILE] [--registry FILE] [--json]` MUST accept evidence.py
  release's options with its usage rules and texts; `--python` (the interpreter for the citation tool) is new. The root
  defaults to the current directory (declared difference: evidence.py defaults to its own repository; the thin wrapper
  passes `--root`).
- **FR-002**: assemble MUST run evidence.py's steps in order with the same step names (run-all when not `--run`, verify,
  claims holm, claims table, tables, lineage when numbers.md exists, reproduce when a build is given, cli-reference,
  drift-check, citations), record each as {name, exit, outcome, error} with the error's root path scrubbed to `<root>`,
  and write the release table list into the run folder before lineage.
- **FR-003**: Each step MUST call the ported command of the evidence tool (run-all MG-950, verify and lineage MG-910,
  claims, tables and drift MG-911, results MG-912, reproduce MG-954, the CLI reference through MG-916's catalog page
  target) with the same arguments and capture its exit code, JSON document and last error line as evidence.py's
  in-process capture does; citations stays the retained Python tool, started as `<python> -I
  scripts/experiments/citations.py --paper-dir <root>/docs/lab/paper --out-dir <work>/citations --json` with a 900 s
  timeout; the interpreter is `--python`, else MG_EVIDENCE_PYTHON, else `python` on PATH, never written into the manifest.
  run-all runs as a child process; the other steps run in-process with captured results.
- **FR-004**: The manifest MUST equal evidence.py's (schema midigenesis.r6.release_manifest.v1: of_record, evidence,
  run, bundle, selfcheck, entries in registry order with weight, family, p_raw, adjusted_p, round_adjusted_p, outcome,
  result and reason, holm, steps, reproduce, e26, drift, citations, claim_statuses, outputs, outcome) and README.md
  MUST equal `readme_md` byte for byte, including its command lines.
- **FR-005**: check MUST equal evidence.py's (schema midigenesis.r6.release_check.v1; defects in evidence.py's order
  with codes incomplete, hash_mismatch, selfcheck_failed, claim_status_mismatch, holm_mismatch and reproduce_differs;
  findings block).
- **FR-006**: The tool MUST make no stage, commit, tag, upload, push or release of any kind (it writes files only): it starts only run-all, reproduce, the
  studio program for the CLI reference and the citation tool, all through the process helper, runs no git command at all
  and contains no network code (owner release hold).
- **FR-007**: Exit codes MUST be 0 when the command did its job (verdict in outcome or defects), 2 usage, 3 io, 5
  validation (a malformed registry, a missing required key, FR-008); `--json` wraps the document in the mg.evidence.cli/1
  envelope with its schema under docs/cli/schema/; without it stdout is evidence.py's `dumps` document.
- **FR-008** (research condition 10): every key the release reads from another program's output MUST be classed
  required or optional from its emitter with a file:line citation in the contract (run-all summary, entry status
  records, self-check document, bundle manifest, verify result, family and claim tables, results registry rows,
  E-26 result, evidence-build record, drift document, citation report). Optional keys keep evidence.py's default
  exactly. A missing required key MUST exit 5 naming the key and the file; in a run of record that means fix and rerun,
  never an exclusion. The equivalence report lists every old silent default (`.get(...)`, `or {}`, `or "missing"`,
  `or "not_run"`) with its class.
- **FR-009** (research condition 5): every raise of evidence.py's release path MUST map to a matching outcome: Fail
  usage and io texts to the same exit and text; a step's Fail to that step's recorded exit and error (as `captured`
  does); the citation tool's ValueError, TimeoutExpired or OSError to the not_run citations block; a step that crashed
  with an unexpected exception (evidence.py let it end assemble with a traceback) to that step's record with exit 3 and
  `internal: <what>`, the remaining steps still run (declared difference).
- **FR-010**: The tool MUST stay Qt-free and network-free (the mg_evidence link guard) and write root-relative paths or
  folder names only.
- **FR-011**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): the MG-826 planted root with synthetic
  entries, a synthetic evidence-build record naming the development binaries, a planted manuscript and planted copies
  of the release; assembly from `--run` (the same run folder for both tools) and `--dev-bin`; `--bin-root` only on that
  planted root (P class, MG-951 precedent), with the harness refusing the repository root; the of-record path (re-run run files copied into the results folder) is reached in tests only on that planted root. Never the repository's
  results, the committed evidence release, the holdout, its backup or the sealed briefs; committed fixtures that need
  holdout path text carry `@HOLDOUT@`, replaced at run time. The comparison MUST be mechanical (`mg_evidence equiv`).
  Only the volatile fields (the work-folder stamp in `run.folder` and `bundle.path`, step errors that carry it) and the code-identity
  fields declared in the path map before merge may differ. The feature delivers the path-map rows,
  specs/955-mg-955-mg-evidence-release/equivalence.md and the release part of the orchestration section.
- **FR-012**: Verdict tests MUST print their OK line only on a full pass (or use FAIL_REGULAR_EXPRESSION), each with one
  planted failing-verdict case it expects to fail. Tests that start the studio CLI (midigenesis_ws) MUST be registered
  only `if(TARGET midigenesis_ws)`.
- **FR-013**: evidence.py and citations.py MUST stay unchanged; governance.r6_release_complete, governance.r6_release_verify
  and governance.r6_release_reuse keep their names, labels, timeouts and pass expressions and gain a pass over the new
  tool; frozen.json, the files it pins, the claim-table rules, the multiplicity registry and the deviation-log
  registration rows stay byte-identical (read only).

### Key Entities

- **Release manifest** (midigenesis.r6.release_manifest.v1): as FR-004.
- **Entry row**: id, weight, family, p_raw, adjusted_p, round_adjusted_p, outcome, result (re-run | reused | not_run),
  reason.
- **Step record**: name, exit, outcome, error.
- **Release check** (midigenesis.r6.release_check.v1): outcome (verified | defects), defects [{code, detail}],
  of_record, findings {drift, citations, e26, claim_statuses}.
- **Release table list** (midigenesis.r6.table_list.v1): tables [{id, results}], numbers [{id, result, field}].

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: From the same planted run folder, release-manifest.json, README.md and every listed output file are
  identical old vs new apart from declared fields (0 undeclared differences).
- **SC-002**: The planted check cases (a missing output file, an altered output file, a missing entry, an unregistered
  entry, a bundle hash mismatch, a claim status mismatch) give the same defects in the same order old and new, 6 of 6.
- **SC-003**: The planted assemble failures (no summary, no bundle, two sources, an output under docs/lab/paper) give the
  same outcome or exit and text old and new, 4 of 4.
- **SC-004**: No test changes the planted root's committed evidence release outside `--out`, and no git tag, branch or
  remote change exists after the tests (refs before equal after).
- **SC-005**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_release)$"` passes.

## Assumptions

- MG-953 (clean-room helpers, `relTo`), MG-911 (claims, tables, drift) and MG-912 (results registry) are the plan's
  predecessors; MG-910 (verify, lineage), MG-950 (run-all), MG-954 (reproduce) and MG-916 (the CLI reference target and
  the build check) are also needed and are added as dependency notes (reversible lead decision, applied in the daily
  amendment window).
- README.md keeps evidence.py's command lines (`python -I scripts/experiments/evidence.py release assemble|check`,
  `... reproduce --build-dir <evidence build>`) so it stays byte-identical; those commands keep working through the
  MG-964 thin wrapper, which may change the text later as its own declared change.
- Estimate: 2.5 h (plan value 1.5 h; raised because assemble orchestrates ten steps across six ported commands plus
  the citation tool, and check recomputes the claim and Holm tables); under the 3 h split limit, so no split.
- When it can be implemented: after MG-953, MG-954, MG-910, MG-911, MG-912, MG-916 and MG-950 (with MG-951 and MG-952)
  are on main. The plan's schedule puts group OB in slot S3 on Tue Dec 8 from 10:36; MG-955 comes last in the group
  because it calls reproduce.
