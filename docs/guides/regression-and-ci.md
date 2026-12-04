# Regression and CI evidence (MG-570)

How a batch of features is regression-tested on native Windows, on the Qt-free core and on hosted CI, and how the
recorded evidence is checked so that nothing passes on a missing test. The checker is read-only:
`scripts/gate_evidence_check.py` never runs a gate, never writes the ledger and never triggers or re-runs CI.

## 1. Native gate (lead)

From a clean merged `main`:

```powershell
powershell -ExecutionPolicy Bypass -File scripts/run-gates.ps1 -Feature MG-XXX `
    -Steps "configure,build-debug,build-release,test-release,core-configure,core-build,core-test"
```

`run-gates.ps1` writes `.autonomy/evidence/MG-XXX/<run>/manifest.json` with the exact commit, the dirty flag, and per
step the command, exit code, log path and log SHA-256. Debug is compiled; Debug tests are not run (owner rule).

## 2. Check the recorded gate offline

```powershell
python -I scripts/gate_evidence_check.py manifests            # latest gate referenced by a passing ledger record
python -I scripts/gate_evidence_check.py manifests --manifest .autonomy/evidence/MG-XXX/<run>/manifest.json
```

Refused when: the commit is not a full 40-hex commit in the history; the tree was dirty; a step exited non-zero; a log
is missing or its SHA-256 differs; configure, Release build, Release tests, core configure, core build or core tests
is missing (core steps must name a `windows-msvc-core-` preset); a test log's summary is not 100 %, its distinct result
lines differ from the summary count, or a result is not run, skipped, disabled, failed or timed out. CTest runs this on
every Release test run (`governance.gate_evidence`), so a bad recorded gate fails the suite.

## 3. No pass on missing tests

```powershell
python -I scripts/gate_evidence_check.py ctest-list --revision <gated commit> --out list.txt
```

This exports the gated commit with `git archive` into a new temporary folder, configures the `windows-msvc` and
`windows-msvc-core` presets there (nothing is built) and writes the `ctest -N` names of the
`windows-msvc-release`, `windows-msvc-core-debug` and `windows-msvc-core-release` test presets. `verify` compares each
gate test log with the list of its preset: a registered test absent from the log, or a logged test that is not
registered, refuses; a list made at another commit refuses; no list refuses.

## 4. Hosted CI of the same commit

```powershell
python -I scripts/gate_evidence_check.py verify --manifest .autonomy/evidence/MG-XXX/<run>/manifest.json `
    --ctest-list list.txt --ci --out report.json
```

`--ci` reads the `windows-ci` workflow for the gated commit with `gh run list` / `gh run view --json` (read-only,
the owner's authenticated `gh`); `--ci-json FILE` reads saved data instead. The newest completed run must be
`success`, every job successful and the step "Test Release (headless)" successful; a missing, unfinished, cancelled or
failed run refuses, and other runs of the commit are listed in the report. With `--ci-log FILE` (the build-test job
log from `gh run view <id> --log --job <job>`) the CI test log is checked against the Release list as well.

Hosted CI scope (owner decision): Windows 2022 runner, MSVC 2022, Qt 6.11.1 (Qt 6.8 is no longer tested); Debug is
compiled in its own job and not tested; Release tests run; there is no Qt-free core job, so core evidence comes from
the native gate. A pushed commit whose CI run was cancelled by a newer push has no CI verdict of its own.

## 5. What "verified" means

Exit 0 and verdict `verified` only when all of sections 2 to 4 hold for one commit. Exit 1 lists every finding as
`REFUSED ...`; exit 2 means the input could not be read or `git`/`gh`/`cmake` failed, which is never a pass. Keep the
report, the list and the console output with the batch evidence.

## 6. Ledger rules after a gate

A spec or plan edit after the gated revision makes the evidence stale (`ledger.py validate`: "stale evidence"). A pure
wording change does not need a new gate (owner, 2026-12-04):

```powershell
python -I scripts/ledger.py wording MG-XXX --note "clarified FR-004 wording; no requirement change"
```

`wording` is refused unless `spec.md` has exactly the same set of `FR-###` and `SC-###` identifiers as at the gated
revision (the text may change, the identifiers may not). It stores the note with the git blob hashes of the current
`spec.md` and `plan.md` (the hash of the working file, which equals the committed blob once the edit is committed, so
the note can be made before or after committing the edit). `validate` then accepts the drift only while both files
still have the noted hashes and the identifier set is unchanged; any further edit needs a new note, and a note made for
another gated revision does not count.

A feature that is `pass` is never moved back to another state: `ledger.py set MG-XXX <state>` is refused and points
to a new MG ID or the next round. Only the owner can override it with `--reopen-owner "<reason>"`; the reason is kept
as a note and appears in the owner review.
