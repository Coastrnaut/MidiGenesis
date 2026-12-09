# Certificate B check list, for the candidate SHA (prepared 2026-12-09)

This is research's working list for certificate B (steer.md FZ-05, §9 stage 3). It is run once on the exact candidate
SHA the PM sends. The result goes into docs/lab/agents/readiness/mg-769-readiness.md, section B, with one line per
item: pass, limitation, run blocker (entry) or global blocker. Everything here is read-only. Research makes no product
edits, runs no registered mode, and never opens, lists, hashes or searches out/r6-holdout or its backup. Searches use
`git grep` on the candidate tree, or prune the holdout first.

## 1. Identity and delta

- [ ] The candidate SHA, its gate manifest (all steps ok, counts, known-flaky, skipped tests) and the log hashes. The
  three CIs (Windows, Linux, macOS) are green on the candidate itself, not an ancestor.
- [ ] The changed paths from cac9854ca (the pre-check base) to the candidate, sorted into: registration files, entry
  analyses, mg_evidence and runner, product, tests, docs. Every non-doc change is accounted for by a known MG id or
  chore.
- [ ] Driving inputs: the per-class tree hashes (FZ-02 safeguard 6), recomputed by research from git objects at the
  candidate and compared with certificate A. The configure-time doc inputs are counted in the build class
  (safeguard 3).

## 2. Registration

- [ ] `mg_evidence freeze check` (or the frozen.json recomputation) on an archive of the candidate: the 42 entry
  hashes, the claim-table rules and the multiplicity registry with 17 primaries.
- [ ] Registration files byte-identical to the approved baseline: frozen.json, multiplicity_registry.json,
  experiments-r6.md entry texts, claim-table-rules.md, decision-rules.md, freeze.py and studio.py (MG-965
  amendments 002/003).
- [ ] Deviation logs append-only from the baseline. Rows 26 to 31 match the owner-approved texts byte for byte, and
  each carries its approval line. Row 31 only if approved.
- [ ] runner_version stays r6-runner/1.0.0 in kRunnerVersion and in Python.

## 3. Track C equivalence

- [ ] The equivalence report is complete: each D/S/P/I class and the path map. The rulings stand: D3 accepted, D16
  fixed, D21 declined, D27 closed.
- [ ] E49 D16: the recorded D and dry-run seeds are at least 10000000 and off run_seeds; E49-D16-refused is present;
  r7_equiv_e49 passes.
- [ ] MG-976..982: the converted tests, the mutation maps (every case agrees, exclusions named in amendments) and the
  retained independent oracles.
- [ ] MG-963/964 wrappers: r7_evidence_slim registered, with the bundle narrowing as ruled. MG-963 runner_slim E06 and
  E29 stay a per-entry run blocker until the serial comparison on the frozen runner passes.
- [ ] MG-944/947 on the X38 corpus: hashes only. Nothing per arm is computed or written before the runs.

## 4. FZ-01 and FZ-02 (measurement containment)

- [ ] F1: the freeze builds and records mg_evidence and mg_evidence_poll with sha256.
- [ ] F2, F3 and F4: registered mode refuses each of the following, with a planted test for each: no
  `<bin-root>/release/mg_evidence`, MG_EVIDENCE set, a dev tree only, a mismatched bin-root, a binDirs.front()
  fallback, and E26 arm B outside the parent's clean-room path (all six arm-B conditions).
- [ ] F5 and safeguard 5: run_environment records python and -I, autocrlf, .gitattributes, TEMP/TMP (refused inside a
  repository), drives, the QT_* and MG_* variables with no secrets, PYTHONDONTWRITEBYTECODE=1, and CMAKE_MAKE_PROGRAM
  (the Vivado ninja refused).
- [ ] Safeguard 2: the clean check uses `--untracked-files=all --ignored` with the class pathspecs, and refuses unless
  `show-toplevel` equals the root. It runs before and after each run. Planted tests: a nested root refused, TEMP inside
  a repository refused, a planted `__pycache__` refused, and no `__pycache__` after a dry run.
- [ ] Safeguards 1, 4 and 6 are in amendment 001 and operator-contract.md §8: the dedicated execution worktree, the X38
  MANIFEST check before E13 and E56..E58, the evidence-build records, the holdout through MG-776 only, and research's
  independent recompute.
- [ ] FZ-06: the recorded-call config and program check in the runbook for every entry, and E01 checked call by call.

## 5. No-peek audit through the last gate

- [ ] The approved exposures, disclosed exactly as written: rows 27 (E32 main-01), 28 (E04), 30 (the clean-4 album
  loop) and 31 (E47, if approved).
- [ ] The E04 product test on dev songs (c3edfe1a2), the E47 harness on dev pop at seed 7 (94c17b899) and the C57 route
  test on dev songs (4e4e03959): still in place at the candidate.
- [ ] The registered-song test audit is repeated on the candidate delta. No test asserts or prints an outcome of a
  registered unit (song x registered seed x registered condition). Hits are classified as inputs, simulated, off-list
  seed (a paper limitation line) or exposure (a row).
- [ ] The MG-976..982 repack (owner "Repack before the gate"): per entry, the old per-blob files at f373e05e9 (14,538) equal the decoded blobs.jsonl at the candidate by (path, sha256), and the manifests still resolve.
- [ ] The committed recorded captures (tests/r6/*/recorded, tests/evidence) on the candidate: no real outcome of a
  registered unit.
- [ ] Holdout custody events: assessed privately with the PM only, never in a committed text.

## 6. Run-specific conditions (FZ-15 and §8.3)

- [ ] E02 floor; E29 ties; E43 independent n; E03 ENERGY; E17 with all 24 songs, cadence and identity; E44 with 480
  rows and 4 families; E51 and E52 reference limits (E52 excluded as an arm); E59 controls; E64 fixed pre-cell rule;
  E26 and E39 modifiers (M-2, 8 of 17); E11 pool.
- [ ] E15 (FZ-08): the D7 stack-overflow recheck on the candidate gate build.
- [ ] E01: core-release and fp-fast-probe are present in the evidence build.
- [ ] E32: part 1 on the C59b fixtures; research.r6_e32_fixtures (14 checks) passes; part 2 is not run.
- [ ] E04: research.r6_e04 passes on the first attempt in the candidate gate (time recorded).
- [ ] The run-readiness matrix (docs/lab/round7/run-readiness-matrix-2026-12-08.md) is re-checked against the
  candidate.

## 7. Signature

- [ ] Section B is written with every item classified, any global blocker named, the SHA stated and the date and time
  in EST. Engineering's certificate A and the PM's certificate C are on the same SHA.

## Additions after slot-8's report (2026-12-09)

- [ ] `mg_evidence reproduce`: run_environment is VOLATILE. The report names it as excluded and prints both
  environment records with every differing field, and toolchain and ucrtbase differences feed the
  reproduction-rules §3 cause labels.
- [ ] A per-run runbook check: each run of record's run_environment equals the freeze record's for compiler,
  CMAKE_MAKE_PROGRAM, python and -I, ucrtbase and PYTHONDONTWRITEBYTECODE. TEMP inside a repository is refused.
- [ ] slot-8 fixes (566ff5437 and the E90 follow-up): safeguard-5 order, deviations.cpp committedAt `git log` guarded,
  E90 dry-path rev-parse/status guarded, each with a GIT_TRACE planted test; the reproduce `__pycache__` case.
- [ ] Manifest changes limited to run_environment (new), scripts_r6_sha256 and cleanroom_record (E26 arm B only);
  runner_version unchanged.
- [ ] F5 Python pin fixed at the freeze: a freeze-environment record (python version, interpreter path and sha256, -I,
  PYTHONDONTWRITEBYTECODE, ucrtbase, compiler, make_program) written at the freeze and bound to it by sha256 or the
  same commit; runbook item 9 compares each run against it, not against run notes.
- [ ] freeze-env (6b701fff1): evidence.r6_freeze_env (41 checks) passes on the candidate. Item 9 re-runs freeze-env
  before each run and compares every pinned field (interpreter sha256, version, isolated, ucrtbase, crt_mode,
  math_runtime, compiler, make_program, root_head, evidence_build_sha256). The interpreter path and the shell's
  bytecode value are reported only. A no-update rule covers the window, and the in-code check goes on the sweep list.
