# Data Model: MG-1202

## Gate manifest (manifest.json) — changed
- `preset_family` (string, optional): present only when the run's family differs from the host default
  (`windows-msvc` on Windows, `linux-gcc` elsewhere); placed after `kind`. Absent = host default.
- All other keys, order and meanings unchanged.

## pins-digest.txt — new, in the run folder
- Written once all requested steps passed, when the executing checkout has tests/fixtures/pins-manifest.json.
- sha256 of the file text with CRLF line ends read as LF.
- Lines `<sha256 lowercase>  <repo-relative path>` (two spaces), sorted by path, one per `files[].path` of the pins
  manifest; `MISSING` instead of the hash for an absent file. LF line ends, trailing newline.

## family-parity.txt — new, parity report
- Header: `family-parity: PASS|FAIL`, VS run folder, Ninja run folder, source revision, families, pins source per side
  (`run` or `committed`).
- Sections: steps compared with test counts; per-test differences `<step>: <test>: vs=<result> ninja=<result>`;
  pins differences `<path>: vs=<hash> ninja=<hash> committed=<hash>`; required tests missing or not passed;
  known-flaky tests per side (information).

## Validation rules
- Same `source_revision`; `worktree_dirty` false; every step exit 0 in both manifests.
- VS family: key absent or `windows-msvc`; Ninja family: key `windows-msvc-ninja`.
- Same set of test steps; same test names and final results per step.
