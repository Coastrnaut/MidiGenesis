# Round 6 reproduction plan (draft, research lead, 2026-12-06)

> **Superseded 2026-12-09 (research).** The owner set a new reproduction order on 2026-12-09: "ok first reporduce on windows, then on linux, then on macos". The plan of record is now `docs/lab/research-review-audit/rev13-reproduction-plan.md` (REV-13). The body below is kept unchanged as the earlier draft. Mapping of the old tracks:
>
> - Old Track A, independent second Windows host: its recompute leg (A1) is now step W, "same-host recomputation (Windows, same frozen binaries)": every reported RC1 number recomputed from the stored outputs with the frozen bin-root binaries (manifest `cddd8b152`), zero paid calls, exact equality. It is a repeatability check, never called independent (deviation item 40). The old Windows A2 and A3 legs are dropped. The independent-host role moves to the macOS step.
> - Old Track B, Linux same commit: retired. Linux is now Track A, "same host, same commit, alternate OS and toolchain (Linux under WSL2)", legs A-L1 (dev fixtures), A-L2 (recompute from stored outputs) and A-L3 (offline re-execution of the RC1 offline entries), under the REV-13 section 4 tolerances. Not independent (deviation item 38, `8d24fd057`).
> - Independent host: "A-ind (macOS arm64): independent host, cross-platform, same project team". It is the first independent-host leg, not an independent group. Unpatched `macos-appleclang-release` build, cross-architecture tolerances; a needed platform patch means "not reproduced (platform patch needed)" (deviation item 39, `cb74b0013`).
> - Order: W, then Linux Track A, then macOS A-ind. This note does not change Track C. No step has run, and no outcome exists. Commands: `docs/lab/research-review-audit/trackA-commands.md` (in preparation).

This plan covers rebuilding the Round 6 evidence and re-running its experiments in a second environment. It is a plan only. Nothing here changes the MG-769 evidence build, the 42 frozen entries, the v2 grading rules or any result of record. The paper claims reproduction only after it has been observed, and only in the scope observed.

Owner decision, 2026-12-06, in the research session. Asked to choose between freezing on Windows now and porting afterwards (A), or adding Linux support before the freeze (B), the owner answered "A is fine". The owner had said earlier that Linux support is wanted anyway. Steering references: 1C (no extra feature wave before the freeze), 9B (no build-input merges during the evidence window), and the reproduction line in docs/lab/agents/steering/2026-12-06.md.

Owner direction, 2026-12-06 late evening EST, relayed by the PM with the owner's exact words: "change of plans, i want to execute all of round 7 before running the freeze and experiments". This supersedes the "A is fine" timing above for the engineering items: Linux support and the Python simplification now land before MG-769, so the frozen commit builds on Windows and Linux, and the simplified experiment code is what runs the record. The Round 7 studies themselves stay after the freeze (PM reading, agreed by research).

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

## Track B: Linux, same commit (labelled separately)

1. **Precondition.** Linux support lands before MG-769 (owner direction above). The frozen commit builds on Windows and Linux from the same source, with no platform patches. Engineering amends the CLAUDE.md "Native Windows x64 only ... No WSL" hard rule. A Track B run on a commit that needs any patch is invalid, and is reported as not reproduced.
2. **Run of record.** The run of record stays on Windows (the evidence-build record). The Linux run is a reproduction only. It is never pooled with the record or with Track A.
3. **No-peek.** Before the Windows run of record exists, Linux CI and tests use development fixtures only. No registered entry runs on registered evaluation inputs on Linux before then.
4. **Environment.** WSL2 (distribution and kernel named in the report) on the evidence PC, or a native Linux host if available. A WSL run is not an independent-host reproduction, and the paper says so.
5. **Runs.** The same runner and seeds, launched by an agent session inside Linux. Offline only, with no provider calls.
6. **Reporting.** "Same commit, alternate OS and toolchain".

## Comparison rules (fixed before any reproduction run)

Write `docs/lab/paper/v2/reproduction-rules.md` and commit it before the first reproduction build. It fixes:

- **Notes.** Realised notes must be identical, compared by the canonical note hashes (`notes_sha256` / `identity_sha256`) per song, seed, arm and track. No tolerance.
- **Files.** SMF byte identity is expected on Track A. On Track B it is reported but not required, since the writer may differ by platform, as long as the note hashes match.
- **Metric values.** Exact on Track A. On Track B, an absolute tolerance per metric family, declared in the rules file with its reason (floating-point order across compilers) before any run. Integer counts and categorical outcomes must be exact.
- **Outcomes.** Each entry's outcome category (support, null, contrary, not_estimable, not_run and the rest) and the sign of every primary estimate must match. A raw p may differ only within the declared tolerance.
- **Mismatches.** Every mismatch is listed with the first differing event or value and a cause from a list fixed in the rules file. "Unexplained" is a valid cause, and the reproduction then fails for that entry. Tolerances, seeds and code are never changed after outputs have been seen.
- **Run of record.** It is never overwritten. Reproduction outputs live in their own folder (Track A and Track B separately) in the private MidiGenesis-out repository, with hashes committed in this repository.

## Track C: equivalence of the simplified experiment code (before the freeze)

The owner directed, through the PM: "the python experiments are too complex to follow, add more c++ code to simplify the python scripting ... if that means adding more cli then do it". Timing is now before the freeze (owner direction above). There is no run of record to reproduce yet, so Track C becomes a pre-freeze equivalence proof:
- old pipeline vs new, per entry, on development, synthetic and planted inputs only;
- never registered evaluation inputs, the holdout or its backup;
- under the identity and tolerance rules of `reproduction-rules.md`.

The conditions are in the deviation-log pre-run row of 2026-12-06 on M-4. The equivalence report is committed before any old Python is removed. Old code stays in git history. The input list is in `docs/lab/round7/python-simplification-input.md`.

## Order and owners

1. **Research:** write and commit the comparison rules file after MG-769 and before any reproduction build.
2. **Engineering:** Linux support and the simplified experiment code, as Round 7 work under normal Spec Kit governance, merged before MG-769 (owner direction). Nothing is merged during the evidence window.
3. **PM:** schedules Track A once a second Windows machine is available, and Track B after the Windows run of record. The PM also records resource needs.
4. **Research:** runs both tracks through agent sessions, writes the reproduction report, and enters the result in the paper's reproducibility section in the scope observed.

## Not in scope

- No new experiments, arms or analyses.
- No re-grading of claims from reproduction outcomes. A failed reproduction is reported as a finding about reproducibility and cited beside the affected entry.
- No portability claim beyond the environments actually run.
