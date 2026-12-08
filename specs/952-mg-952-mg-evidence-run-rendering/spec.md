# Feature Specification: `mg_evidence run` rendering: result.md, the wording guard, the deviation report and the manifest (MG-952)

**Feature Branch**: `feat/mg-950-952-orchestration-1`

**Created**: 2026-12-07

**Status**: Draft

**Input**: Round 7 plan entry MG-952 (docs/lab/engineering/rounds/round7/round7-plan.md, group OA). It moves result.md
rendering, the null-result wording guard, deviations.md and manifest writing from run_experiment.py into
`mg_evidence run`, which completes the finish that MG-951 starts. Acceptance is research's
docs/lab/paper/v2/equivalence-checklist.md section 5: rows O2 (run manifests) and O5 (wording lint), inputs 5.1, record
identity 5.3.

## Clarifications

### Session 2026-12-07

- Q: Does this feature also run the wording guard as a lint over every committed result.md? → A: No. The repository-wide lint is MG-915's `result wording` command. This feature calls the same guard library inside the run's finish. Its test also runs the in-run guard and the lint over the repository's result.md files once and requires the same findings in the same order (row O5).
- Q: How are Python's text forms of objects and lists in result.md reproduced, given that their key order matters? → A: The analysis step writes its result into the analysis report without sorting keys, and the tool reads it keeping document order. The renderer then writes Python's repr: single-quoted strings, None, True, False, shortest float repr, and objects in insertion order. The result.json write keeps write_json's own form.
- Q: What happens when copying to `--evidence-dir` fails partway? → A: The run files in the output folder are already complete. The command stops with io exit 3, naming the folder relative to the root, and leaves whatever was copied, as an OSError ends the Python runner (declared, condition 5).
- Q: Is the `outcome:` line printed to stdout exactly as before? → A: Yes. It is `outcome: <outcome>`, followed by `: <reason>` only for not_run and not_estimable with a reason, then a newline, on stdout. Invalid-result diagnostics go to stderr before it, as today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same result page and deviation file for every run (Priority: P1)

After `mg_evidence run` has validated an analysis result (MG-951), the tool writes the run's human-readable files:
- result.md: the outcome block for support, null, contrary, not_estimable and not_run; the primary metric, estimate,
  interval, raw p and MDE; the equivalence margin and TOST line; the quoted paper consequence; the exclusions count;
- deviations.md: the runner deviations, the analysis notes, and the generated deviation report section (classes D1-D10
  and X1-X6, the registry statement).

Then it writes manifest.json (with raw_tables when the run wrote raw.json or declared it not representable), copies the
five run files with runner-run.json into `--evidence-dir` when given, and prints `outcome: ...`. Research and the paper's
evidence tables read these files, so they must not change when the runner moves.

**Why this priority**: result.md and deviations.md are what readers and reviewers see. The manifest is the run's record
and is part of every reuse decision (row O2).

**Independent Test**: on the MG-951 dry runs of the wave 1 entries on the planted root, and on planted results for each
outcome branch, result.md and deviations.md are byte-identical to run_experiment.py's, and manifest.json differs only in
the declared 5.3 fields.

**Acceptance Scenarios**:

1. **Given** a planted support result with an interval, test, MDE unit, margin and TOST block, **When** it is rendered,
   **Then** result.md equals render_md's bytes.
2. **Given** a not_estimable result with a coverage table (rows as objects) and one with a coverage list (rows as plain
   values), **When** it is rendered, **Then** the table and the list match render_md, including Python's text form of
   the values.
3. **Given** a not_run refusal, **When** it is rendered, **Then** result.md says not run with the reason and never words
   it as a null result.
4. **Given** a run folder with attempts, a manifest and a declared.json, **When** the finish runs, **Then** deviations.md
   holds the same deviation lines, the Notes section and the generated section between the
   `<!-- mg-deviation-report:begin -->` and `<!-- mg-deviation-report:end -->` markers as run_experiment.py.
5. **Given** `--evidence-dir`, **When** the finish runs, **Then** the five run files and runner-run.json (command,
   exit_code, outcome, files_sha256, revision) are written. The command field names the new tool; it is a declared 5.3
   field.

---

### User Story 2 - The null-result wording guard catches the same sentences (Priority: P1)

The wording guard reads the rendered result.md and adds one deviation line per finding (`wording guard: result.md line
N rule (text)`). It never changes the outcome or the exit code. The rules are:
- `no effect`, `no difference`, `did not change` and `same as` need `equivalent within` in the same paragraph;
- `significant` (and `non-significant`, `significantly`) needs `adjusted p` and a claim-reason id in the same paragraph;
- a null result names a numeric margin (or `margin: not declared`) and the MDE.

**Why this priority**: row O5. A null result worded as "no effect" is the overclaim the paper's rules forbid.

**Independent Test**: one planted null-result sentence per banned wording, plus the quoted-consequence exemption and a
clean text, give the same findings (line, rule, text) and the same deviation lines in both runners.

**Acceptance Scenarios**:

1. **Given** a planted result.md paragraph with "no difference" and no "equivalent within", **When** the guard runs,
   **Then** it reports rule overclaim with the line and the matched text, as wording_problems does.
2. **Given** a null outcome without a numeric margin or MDE, **When** the guard runs, **Then** it reports
   null_without_margin and null_without_mde at the Outcome line.
3. **Given** a banned word inside the quoted paper consequence line, **When** the guard runs, **Then** it reports
   nothing for that line.

### Edge Cases

- A result value that is a float renders with six significant digits (`.6g`), so 1e-05 stays `1e-05`; other values use
  Python's text form (None, True, False, lists and objects in Python's repr). The port reproduces those forms.
- A result without `primary` (a census or check) renders `none (census or check)` for the interval and `-` where Python
  shows `-`.
- A result.md with CRLF line ends is checked after CRLF to LF, as the guard does.
- The deviation report cannot read the git commit time of the analysis folder (no git): D6 is reported as not checked,
  as today.
- A deviations.md already holding a generated section (a re-run of the report): the section is replaced and all other
  text is kept.
- `--evidence-dir` cannot be written: io exit 3, as a Python OSError would end the old runner (declared, condition 5).
- No home-directory path appears in result.md, deviations.md, manifest.json or runner-run.json.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The finish MUST render result.md from the finished result with render_md's exact lines and texts for each
  outcome branch, using Python's number and value text forms (`fmt`: `.6g` for floats, otherwise Python's str or
  repr, with object keys in the analysis's insertion order, carried through the analysis report unsorted).
- **FR-002**: The finish MUST run the wording guard of the MG-915 wording library over the rendered text and add one
  deviation `wording guard: result.md line N rule (text)` per finding, never changing the outcome or the exit code. The
  four rules, the paragraph scope and the quoted-consequence exemption are wording_problems'.
- **FR-003**: The finish MUST write deviations.md as run_experiment.py does: the `# Deviations Exx` header, the
  deviation lines or `none`, the Notes section when there are notes, and the generated report section (MG-915
  deviation report over the run inputs, with the manifest just built) merged in with merge_section's rule.
- **FR-004**: The finish MUST add raw_tables to the manifest (`{"raw.json": sha256}` when the run wrote raw.json, else
  `{"not_representable": reason}` when the analysis declared one, else nothing). It MUST write manifest.json after
  deviations.md, write the five run files and runner-run.json into `--evidence-dir` when given, and print `outcome:
  <outcome>[: reason]` (the reason only for not_run and not_estimable), in run_experiment.py's order.
- **FR-005**: The equivalence target for manifests is byte identity except for the fields declared in the path map
  before merge as code identity (rule 5.3). The declared candidates are runner-run.json's `command` (it names
  `mg_evidence run --entry Exx ...` instead of `python -I scripts/experiments/run_experiment.py Exx ...`) and nothing in
  manifest.json. RUNNER_VERSION stays r6-runner/1.0.0, because it is part of the reuse key and of frozen.json. Every
  other difference returns the group.
- **FR-006** (research condition 10): MG-952 reads no studio output. It reads the analysis result's keys:
  - Required: entry, entry_sha256 and mode, which the finish adds on every path (run_experiment.py:1447-1451), and
    outcome, which MG-915's result check has already required (a result without it is invalid_result, exit 5).
    weight, family, moves, support_rule, exclusions, paper_consequence and margin are also always added, but they may
    be null, so render_md's null text is kept.
  - Optional (render_md reads them with defaults), each keeping render_md's default text exactly: weight, family,
    moves, support_rule, reason, coverage, primary (metric, estimate, interval, interval_method, p_raw, test, sided,
    mde, mde_unit, n), margin, equivalence (outcome, interval90, p_tost, method), paper_consequence and exclusions.

  A missing required key MUST be a technical failure (exit 5) naming the key and result.json. In a run of record this
  means fix and rerun, never an exclusion. The equivalence report lists every default with its class.
- **FR-007** (research condition 5): every raise of the old finish MUST map to a matching record. An unwritable output
  or evidence folder (OSError) gives io exit 3 with the path named relative to the root. A missing required result key
  (a KeyError in render_md) gives a technical failure, exit 5. A non-finite number in the result (write_json uses
  allow_nan=False, so the old runner died with an unhandled ValueError and no result.json) gives a technical failure,
  exit 5, naming the field; this is a declared difference.
- **FR-008**: The tool MUST stay Qt-free and network-free. The git query for D6 goes through the existing process
  helper only.
- **FR-009**: Equivalence MUST be shown only on allowed inputs (checklist 1.3 and 5.1): the MG-951 dry runs on the
  planted root with synthetic songs, planted result documents for every render branch, planted result.md texts for the
  guard, and planted run folders for the deviation report. Never registered mode on registered inputs, never the
  R6-004 songs, never the holdout, its backup or the sealed briefs. The comparison MUST be mechanical
  (`mg_evidence equiv`). The feature delivers the path-map rows (render_md, wording guard call, finish, manifest write,
  evidence-dir copy), specs/952-mg-952-mg-evidence-run-rendering/equivalence.md, and the rendering part of the
  orchestration section. The O5 guard-vs-lint comparison reads only the committed result.md texts as text; it
  computes no outcome and opens no song, so no I-class input is used.
- **FR-010**: Verdict tests MUST print their OK line only on an ok outcome (or use FAIL_REGULAR_EXPRESSION), and each
  MUST include one planted failing-verdict case it expects to fail. Tests that start the studio CLI (midigenesis_ws)
  MUST be registered only where that target exists, because the Qt-free core build lacks it.
- **FR-011**: run_experiment.py MUST stay unchanged as the oracle (the thin wrapper is MG-963).

### Key Entities

- **Result page** (result.md): header, entry sha256, weight/family/moves, support predicate, outcome block, exclusions
  line.
- **Deviation file** (deviations.md): header, deviation lines, Notes, generated section (schema
  midigenesis.r6.deviations.v1 rendered).
- **Wording finding**: line, rule (overclaim, unadjusted_significant, null_without_margin, null_without_mde), text.
- **Run manifest** (midigenesis.r6.run_manifest.v1) with raw_tables; **runner record** (runner-run.json): command,
  exit_code, outcome, files_sha256, revision.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: result.md and deviations.md are byte-identical old vs new on every compared run and on planted results for
  all 5 outcome branches (0 differences).
- **SC-002**: manifests and runner records differ only in the declared 5.3 fields (0 undeclared differences).
- **SC-003**: Each banned wording gives the same finding and deviation line in both runners (at least 7 planted
  sentences: the 4 overclaim phrases, `significant`, and the two null rules), and the exemption and a clean text give
  none.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(evidence\.r7_run_rendering)$"` passes (1 of 1).

## Assumptions

- MG-951 (the run driver, validation and manifest document) and MG-915 (wording and deviation-report libraries) are on
  the branch before this feature implements.
- The finish is split as in MG-951 FR-010: MG-951 writes result.json, builds the manifest document and decides the exit
  code; MG-952 renders result.md, runs the guard, writes deviations.md, adds raw_tables, writes manifest.json, copies
  to `--evidence-dir` and prints the outcome line.
- The banned-wording list is the one in run_experiment.py today (OVERCLAIM, SIGNIFICANT, the two null rules). This
  feature adds no new rule.
