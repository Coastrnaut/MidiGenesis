# Round 6 reproduction plan (draft, research lead, 2026-12-06)

This plan covers rebuilding the Round 6 evidence and re-running its experiments in a second environment. It is a plan only. Nothing here changes the MG-769 evidence build, the 42 frozen entries, the v2 grading rules or any result of record. The paper claims reproduction only after it has been observed, and only in the scope observed.

Owner decision, 2026-12-06, in the research session. Asked to choose between freezing on Windows now and porting afterwards (A), or adding Linux support before the freeze (B), the owner answered "A is fine". The owner had said earlier that Linux support is wanted anyway. Steering references: 1C (no extra feature wave before the freeze), 9B (no build-input merges during the evidence window), and the reproduction line in docs/lab/agents/steering/2026-12-06.md.

## What is reproduced

- **Source.** The MG-769 evidence-build commit, read from `docs/lab/engineering/rounds/round6/evidence-build.json` once that record exists.
- **Recorded environment.** Compiler version and flags, Qt version, configurations, fixture manifest and CLI version fields, all as the record states them.
- **Experiments.** The registered offline runs, through the same runner (`scripts/experiments/run_experiment.py`) with the same seeds.
  - All 42 entries are offline. No provider call and no spend are needed.
  - Entries that score the sealed holdout run only after the holdout has been unsealed under its custody rules (R6-235, and the MidiGenesis-out repository after its runs of record). Until then they are listed as "not reproduced (holdout custody)".
  - The RP-031 paid pilot is exploratory and is not reproduced. Its stored outputs can be re-scored offline.
- **Outputs compared.** Each run's `result.json`, `raw.json` (E39 sources), the manifest hashes and the stored song files.

## Track A: independent physical host, same OS family (the reproduction proper)

1. A second Windows x64 machine that is not the evidence machine. It gets a clean checkout of the frozen commit and the MSVC toolset and Qt version that the record names. Where an exact toolset cannot be installed, the version that was used is recorded and the run is reported as a near-match.
2. Build with the record's configurations, from a detached worktree, with no sccache shared with the evidence machine.
3. Run every reproducible entry with the runner, using the record's seeds.
4. Compare under the rules fixed below, before any output is examined.

## Track B: WSL/Linux, an alternate environment (labelled separately)

1. **Precondition.** Linux support lands as an engineering feature after the Round 6 runs of record. It is proposed as a Round 7 item.
   - It needs GCC or Clang presets, Qt for Linux, a Linux CI job, and platform seams for the Windows-specific code. A grep at origin/main finds about 24 source files with `_WIN32`/`windows.h`, in src/cli, cli_ws, gui, qt, mcp, shell, workspace_qt and one in src/evolution, plus DPAPI credential storage.
   - The CLAUDE.md hard rule "Native Windows x64 only" is amended by engineering when that work starts.
   Before anyone builds or runs Track B, the owner gives the engineering lead a direct OK and the "Native Windows x64 only ... No WSL" hard rule is amended (the lead acts only on the owner's own words, 2026-12-06). Until then Track B is a plan only.
2. **Source.** The frozen commit plus the listed Linux port patches. The patches are confined to build files and platform code: no change under src/generators, src/theory, src/analysis, src/mgl or src/core logic. Any patch outside that list is reported, with its diff, as a threat to the comparison.
3. **Environment.** WSL2 (a Linux distribution and kernel to be named) on the same physical PC as the evidence build, or on a native Linux host if one is available. A WSL run is not an independent-host reproduction, and the paper says so.
4. **Runs.** The same runner and seeds, launched by an agent session inside WSL. Offline only, with no provider calls.
5. **Reporting.** Track B is reported as "frozen source plus listed platform patches, alternate OS and toolchain". It is never merged with Track A or with the run of record.

## Comparison rules (fixed before any reproduction run)

Write `docs/lab/paper/v2/reproduction-rules.md` and commit it before the first reproduction build. It fixes:

- **Notes.** Realised notes must be identical, compared by the canonical note hashes (`notes_sha256` / `identity_sha256`) per song, seed, arm and track. No tolerance.
- **Files.** SMF byte identity is expected on Track A. On Track B it is reported but not required, since the writer may differ by platform, as long as the note hashes match.
- **Metric values.** Exact on Track A. On Track B, an absolute tolerance per metric family, declared in the rules file with its reason (floating-point order across compilers) before any run. Integer counts and categorical outcomes must be exact.
- **Outcomes.** Each entry's outcome category (support, null, contrary, not_estimable, not_run and the rest) and the sign of every primary estimate must match. A raw p may differ only within the declared tolerance.
- **Mismatches.** Every mismatch is listed with the first differing event or value and a cause from a list fixed in the rules file. "Unexplained" is a valid cause, and the reproduction then fails for that entry. Tolerances, seeds and code are never changed after outputs have been seen.
- **Run of record.** It is never overwritten. Reproduction outputs live in their own folder (Track A and Track B separately) in the private MidiGenesis-out repository, with hashes committed in this repository.

## Track C: the Round 7 Python simplification (owner direction, 2026-12-06)

The owner directed, through the PM: "the python experiments are too complex to follow, add more c++ code to simplify the python scripting ... if that means adding more cli then do it". Timing: "After runs of record (Recommended)". Each simplified experiment is re-run through its new CLI commands on the frozen evidence-build inputs. It must reproduce the run-of-record result under the comparison rules below before any old Python is removed. Run-of-record outputs are never overwritten. The input list is in `docs/lab/round7/python-simplification-input.md`.

## Order and owners

1. **Research:** write and commit the comparison rules file after MG-769 and before any reproduction build.
2. **Engineering:** Linux support (Track B precondition), proposed as Round 7 work under normal Spec Kit governance. It is not merged during the evidence window.
3. **PM:** schedules Track A once a second Windows machine is available, and Track B after the Linux feature passes. The PM also records resource needs.
4. **Research:** runs both tracks through agent sessions, writes the reproduction report, and enters the result in the paper's reproducibility section in the scope observed.

## Not in scope

- No new experiments, arms or analyses.
- No re-grading of claims from reproduction outcomes. A failed reproduction is reported as a finding about reproducibility and cited beside the affected entry.
- No portability claim beyond the environments actually run.
