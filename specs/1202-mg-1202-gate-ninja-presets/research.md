# Research: MG-1202

## R1 Where the family is recorded
- Decision: top-level manifest key `preset_family`, right after `kind`, only when the family differs from the host
  default.
- Rationale: governance.r6_gate_workflow_manifest_equal pins the default manifest's keys and order to run-gates.ps1;
  `mg_ledger record`/`validate` and `mg_repo_check` read named keys only, so an extra key on Ninja runs is safe.
- Alternatives: always write the key (breaks the key-order test and byte-identity of default manifests); encode the
  family only in step commands (already true, but not explicit for readers; acceptance asks the manifest to name it).

## R2 What "pins-manifest fixture hashes identical" means for two gates of one commit
- Decision: after all steps pass, the gate hashes every file listed in tests/fixtures/pins-manifest.json as left on
  disk (`pins-digest.txt`); parity compares the two digests with each other and with the committed files at the source
  revision (from `git archive` of those paths, extracted with `cmake -E tar` into a temporary folder).
- Rationale: both gates check out the same commit, so the checked-in pins can only differ if a step rewrote one; the
  post-run digest catches that, and the committed digest covers older VS run folders without a digest (G-R8-10).
- Alternatives: per-file `git show` (1600 processes, slow); comparing only the pins-manifest file (misses fixture edits).

## R3 What "golden test outputs identical" means
- Decision: full per-test parity of every common test step by test name and final result, plus a hard requirement that
  every pins-manifest `property_check.test` and every test named `*golden*` passed in both.
- Rationale: golden tests compare outputs with checked-in files byte for byte; both passing against the same goldens
  means identical outputs. Full parity also covers determinism tests that do not carry "golden" in their name.
- Alternatives: re-running golden generators and diffing outputs (needs both build trees alive and the binaries of the
  gate worktree, which agents must not run).

## R4 Parsing ctest logs
- Decision: final result per test name from lines `Test #N: <name> .... <result>` (counted `k/n` lines and uncounted
  retry lines); the last line for a name wins (a retry that passed gives Passed). Results: Passed, Failed, Not Run,
  Timeout, Skipped, Disabled and others as written after `***`.
- Rationale: same line shapes `_gate_known_flaky` reads; generator-independent test numbers are ignored.

## R5 gate-evidence on Ninja-family manifests
- Decision: when `preset_family` is `windows-msvc-ninja`, the required-step check and the ctest -N list matching read
  `--preset windows-msvc-ninja` as `--preset windows-msvc`; every required step must then really use the Ninja preset.
  A manifest without the key must use VS presets (unchanged). Any other family value is a finding.
- Rationale: otherwise governance.gate_evidence fails as soon as a Ninja gate is recorded ("did not run '--preset
  windows-msvc-release'"); strictness prevents a mislabelled manifest from passing.

## R6 Invocation rule
- Decision: document that the Ninja gate is invoked from a checkout at the candidate commit (gate.cmake's steps come
  from the invoking checkout); the self re-run from the pinned commit is a separate backlog id.
