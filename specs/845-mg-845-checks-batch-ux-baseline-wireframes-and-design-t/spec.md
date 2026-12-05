# Feature Specification: Checks batch: UX baseline, wireframes and design tokens

**Feature Branch**: `feat/mg-845-checks-ux-baseline`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-845 (R6-269) Checks batch: UX baseline, wireframes and design tokens. Behaviour: unchanged verdicts in C++. Acceptance: every listed CTest name still exists and passes on main, each negative test still fails on its planted defect, the parity record shows identical verdicts for all 3 ported scripts, `git ls-files` no longer lists them or their harnesses, and governance.r6_repo_check_batch_parity passes. Failure that must be detectable: a verdict differs."

Theme T34 (Portable C++ tooling); informs paper reason C20-R3 (inventory.md; moves no claim reason). Kind: build. Cost: offline, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Same UX and design verdicts without Python (Priority: P1)

A person or agent running the MidiGenesis test suite gets the same pass or fail verdict, with the same defect wording,
for the three Round 3 UX and design document checks (usability baseline, conceptual wireframes, design tokens) as before,
but the checks now run as subcommands of the portable repository checker `mg_repo_check` instead of the Python scripts
`scripts/ux_baseline.py`, `scripts/ux_wireframes.py` and `scripts/design_tokens.py`.

**Why this priority**: the scripts consolidation (owner amendment 2026-12-04) only holds if the verdicts that guard the
Round 3 documents are unchanged; a check that silently passes more is a lost guard.

**Independent Test**: run `ctest --preset windows-msvc-release -R "^(ux\.usability_baseline|ux\.wireframes|design\.tokens)"`
on the current tree; every test passes and reports the same summary line as before.

**Acceptance Scenarios**:

1. **Given** the committed Round 3 design folder, **When** `design.tokens` runs, **Then** it passes with the summary
   `design tokens: 3 themes, N pairs checked, min ratio X, palette min dE Y, 0 defects` with the same N, X and Y as the
   Python checker printed.
2. **Given** the committed wireframe specification, SVGs and wireframes.md, **When** `ux.wireframes` runs, **Then** it
   passes with `wireframes: 14 SVGs, N annotations, 0 defects` (same N as before), including the byte-exact freshness
   comparison against a re-render of screens.json.
3. **Given** the committed usability baseline and the studio replay tool, **When** `ux.usability_baseline` runs, **Then**
   the tool is replayed 3 times and the run passes with `usability baseline: 12 plans, 5 probes, 3 runs, 0 defects`.
4. **Given** the palette dump of the piano-roll palette check, **When** `core.pianoroll_palette_oracle` runs, **Then**
   every dumped value is recomputed by the independent reference implementation and the test prints
   `palette oracle: N values compared, 0 mismatches` with the same N as before.

---

### User Story 2 - Negative tests still catch every planted defect (Priority: P1)

A maintainer who breaks a design token, a wireframe or the usability baseline is still stopped by the negative tests
`design.tokens_negative`, `ux.wireframes_negative` and `ux.usability_baseline_negative`, which now plant each defect
class of the former Python harnesses in a temporary copy and expect the named defect.

**Why this priority**: the negative suites are what proves the checks can fail; dropping a planted case weakens the guard.

**Independent Test**: run the three `_negative` tests; each passes, meaning every planted case was detected with its
named defect wording and the clean copy passed.

**Acceptance Scenarios**:

1. **Given** a temporary copy of the design folder with one seeded defect (low text contrast, low UI contrast, high-contrast
   text below 7:1, token missing in one theme, unknown pair token, palette contrast, palette CVD collision, palette length,
   status without icon, status label not in the glossary, raster or linked or fixed-colour icon, missing icon file, font
   below 12 px, spacing off the 4 px grid, control below 24 px, reduced motion not 0, unknown Qt role, missing Windows
   mapping, missing focus pair, stale contrast table), **When** the design-token check runs on it, **Then** it exits 1 and
   prints the defect named by the former harness; **and Given** the unmodified copy, **Then** it exits 0; **and** the track
   style rule depends only on the stable track id.
2. **Given** a temporary copy of the UX folder with one seeded defect (missing SVG, wrong size, view box mismatch, missing
   title label, missing visible label, missing header item, unmatched callout, unknown capability, too few callouts, font
   below 12 px, coloured fill, stale render, recovery keyword missing, keyboard route missing, responsive rule violated,
   recovery banner missing, wireframes.md markers broken), **When** the wireframe check runs, **Then** it exits 1 with the
   named defect; **and Given** the unmodified copy, **Then** it exits 0.
3. **Given** a synthetic baseline built from the MG-303 plan tables, **When** it is verified, **Then** it has no defect;
   **and When** one aspect is mutated (JSON label, Markdown label, stale Markdown, unknown inventory reference, step ids,
   primary flag, primary total, totals not the sum of steps, run over the ceiling, timing summary, KLM prediction,
   script-error outcome, missing environment field, missing probe, user path leak, target table), **Then** the named
   `DEFECT` line is reported; **and When** a rerun differs in counts, outcome, discoverability or probe observation,
   **Then** the drift is reported, while slower timings below the ceiling are not a defect; **and** the committed
   baseline verifies.

---

### User Story 3 - Parity is recorded and the old scripts are gone (Priority: P2)

The lead and later agents can see, for every ported check, that the old and new verdicts were identical on the current
tree and on every planted negative case, and that the Python files and their harnesses were removed in the same change
that switched the test registrations, with no test name lost.

**Why this priority**: the parity record is the evidence the batch gate and `governance.r6_repo_check_batch_parity`
rely on.

**Independent Test**: `governance.r6_repo_check_batch_parity` passes; `git ls-files scripts/ux_baseline.py
scripts/ux_wireframes.py scripts/design_tokens.py tests/scripts/test_ux_baseline.py tests/scripts/test_ux_wireframes.py
tests/scripts/test_design_tokens.py tests/scripts/pianoroll_palette_oracle.py` prints nothing.

**Acceptance Scenarios**:

1. **Given** the parity record of this batch, **When** `governance.r6_repo_check_batch_parity` runs, **Then** every
   registered test of the batch is recorded under its subcommand, every case has equal old and new verdicts (exit code,
   defect count, defect digest), every replaced file is absent, and the test prints `batch parity: OK`.
2. **Given** the test list before and after the switch, **When** `ctest --preset windows-msvc-release -N` is compared,
   **Then** the two name lists are identical and the empty diff is recorded in the evidence.
3. **Given** a parity record whose old and new verdicts differ for one case, **When** the parity test runs, **Then** it
   fails naming that check and case (the detectable failure of this feature).

### Edge Cases

- Input that cannot be read or parsed (tokens.json, screens.json, baseline JSON, task analysis, inventory) exits 2, as
  the Python checks did; the exit code is part of the verdict.
- The studio replay tool fails or exits non-zero during `ux.usability_baseline`: the run reports a `DEFECT tool:` line
  and exits 1 (same as before).
- The replay takes longer than the 120 s check ceiling: `DEFECT time:` is reported.
- A configuration without Python still registers and runs the ported tests (Python is no longer needed for them).
- The studio replay tool does not finish within 600 s: the run reports a `DEFECT tool:` line naming the timeout and
  exits 1 (the old script's subprocess timeout).
- Generated document sections that named the old script as their generator now name the replacement command; they are
  regenerated in a commit after the parity run and the switch (so parity compares both checkers on the unchanged tree)
  and their checks stay green.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check` MUST provide the subcommands `design-tokens`, `ux-wireframes` and `ux-baseline`, one per
  ported script, with the same operations (`check`/`report`, `check`/`render`, `check`/`verify`/`render`/`write`) and the
  same options where the tests pass them.
- **FR-002**: Each subcommand MUST produce the same exit code (0 ok, 1 defects, 2 unreadable input or usage) and the
  same defect lines (`ERROR ...` for design tokens and wireframes, `DEFECT ...` for the baseline) and the same summary
  line as the Python script on the same input.
- **FR-003**: The CTest registrations `design.tokens`, `design.tokens_negative`, `ux.wireframes`, `ux.wireframes_negative`,
  `ux.usability_baseline`, `ux.usability_baseline_negative` and `core.pianoroll_palette_oracle` MUST keep their names,
  pass regular expressions and test properties, and run the new subcommands.
- **FR-004**: The `_negative` tests MUST plant every defect class of the former Python harnesses (User Story 2) and
  fail when any planted case is not detected with its named wording.
- **FR-005**: The independent palette oracle MUST compare every value of the piano-roll palette dump (colours, canvas,
  contrast, CIELAB per view, minimum delta E and worst pair per view, track styles) with the reference implementation
  of the design-token subcommand within 1e-9, and MUST stay independent of the product palette code.
- **FR-006**: The program runs of the tests (the studio replay tool, the palette dump) MUST be started by CMake script
  drivers, not by the checker; the checker reads their output files.
- **FR-007**: Before deletion, each ported check MUST be run beside its Python original on the current tree and on every
  planted negative case, with both verdicts recorded in `.autonomy/evidence/MG-845/parity.md` and the batch parity record
  `tests/repo_check/parity/r6-269.json`.
- **FR-008**: The three scripts and the harnesses `tests/scripts/test_design_tokens.py`, `tests/scripts/test_ux_wireframes.py`,
  `tests/scripts/test_ux_baseline.py` and `tests/scripts/pianoroll_palette_oracle.py` MUST be deleted in the same commit
  that switches their CTest registrations.
- **FR-009**: The CTest name list (`ctest -N`) MUST be identical before and after the switch, with both lists and their
  diff recorded as `.autonomy/evidence/MG-845/ctest-names-before.txt`, `ctest-names-after.txt` and `ctest-names.diff`.
- **FR-010**: New code and CMake MUST be portable standard C++20 plus CMake/CTest: no Windows-only headers or calls, no
  `cmd` or `powershell`, Qt-free, offline, no download; no `src/` change.
- **FR-012**: The feature MUST NOT contact any provider or network endpoint and MUST NOT change offline behaviour: zero outbound connections, 0 USD (Clarification 2026-12-05).
- **FR-013**: Evidence and parity records MUST contain no credentials and no personal paths or addresses (the baseline's
  leak rule keeps applying to its committed files; evidence uses repository-relative paths where possible).
- **FR-011**: Documentation that names the deleted scripts as the way to run or regenerate these checks MUST name the
  replacement command instead.

### Key Entities

- **Ported check**: one `mg_repo_check` subcommand replacing one Python script; verdict = exit code plus defect lines.
- **Planted case**: a temporary copy of the real input with one seeded defect, named after the former harness test.
- **Parity record**: per check, the tests it serves, the files it replaces and per case the old and new verdicts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The 4 named tests (`ux.usability_baseline`, `ux.wireframes`, `design.tokens`,
  `governance.r6_repo_check_batch_parity`) pass in windows-msvc-release. The count check with the section regex
  `^(ux\.usability_baseline|ux\.wireframes|design\.tokens|governance\.r6_repo_check_batch_parity)` lists all 4 plus the 3
  kept `_negative` tests whose names share those prefixes (Total Tests: 7, unchanged from before the feature); the same
  regex anchored with `$` lists exactly 4. Both counts are recorded.
- **SC-002**: 100% of parity cases (current tree plus every planted case of the three checks) show identical exit codes
  and defect lines; 0 differing verdicts.
- **SC-003**: `git ls-files` lists 0 of the 7 replaced files.
- **SC-004**: The `ctest -N` name lists before and after the switch differ in 0 names.
- **SC-005**: The full Release test suite passes after the final merge of main.

## Clarifications

### Session 2026-12-05

- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## Assumptions

- The `_negative` tests keep their names and become `--self-test` runs of the subcommand (the MG-836 precedent), because
  adding one test per planted case would change the `ctest -N` list, which FR-009 forbids.
- The exit-2 message text (Python exception text) is not part of the verdict; only the exit code is compared.
- `core.pianoroll_palette_oracle` is a harness of `design_tokens.py` (the "via harness" column of the scripts inventory)
  and is ported in this batch.
- MG-844 (UX inventory batch) runs in parallel with the same layout; this feature touches only its own batch files and
  the lines of its own registrations.
