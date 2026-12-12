# Data model: MG-1005 test census

## Listing (input)
- config (string, from `--list`), platform (`windows|linux|macos`), file path; parsed tests[] (see research R1).
- Validation: `kind == "ctestInfo"`, `tests` is an array; else exit 2.

## CensusRow (output `census.tsv`, schema `mg.test_census/1`)
Columns in order (tab separated; `\t`, `\n`, `\\` escaped; list values joined by `;`; empty = not set):
revision, config, platform, name, registration, command, runner, family_size, labels, run_serial, processors,
timeout, resource_lock, fixtures_setup, fixtures_required, fixtures_cleanup, depends, pass_regex, fail_regex,
skip_regex, skip_return_code, disabled, will_fail, working_directory, skip_reason, other_properties, environment_files, files_named, python, timing_s, timing_kind,
timing_source, fingerprint, needs_review, cases, assertions, subject, consumers, safety_group, disposition,
replacement, trigger, last_proof, reviewer_1, reviewer_2, reason.
- Key: (config, name), unique per run (duplicate name in one listing: defect, exit 1).
- other_properties: `NAME=value` pairs (sorted by name) for every property without its own column.
- timing_kind: `single-run`, `running-average`, `unknown` (file given, test absent) or `not-given`.
- fingerprint: research R5. needs_review: `;`-joined subset of `added`, `changed`, `uncertain`, `critical`, empty when
  none.
- Review columns (cases .. reason) are copied from `--previous` only when the fingerprint is unchanged; never written
  by the tool otherwise.

## Summary (`summary.txt`)
Per config: `config=<c> registrations=<n> families=<f> largest-family=<key>:<size> cases=unknown assertions=unknown
cases-reviewed=<k> command-unresolved=<u> uncertain=<x> digest=<sha256 of sorted "config\tname" keys>`; then
`only-in <config>: <names>`, `added:`, `removed:`, `changed:`, `renamed-candidate` and `not-compared` lists, `unreferenced-registration-files:` and the final
line `test census: OK rows=<N> configs=<C>` or `test census: DEFECTS <d>`.

## ScopeLog (`scope.log`)
Header lists the exclusion names; one line per decision: `root <rel>`, `excluded <rel> (name)`,
`not-followed <rel> (link)`, `inaccessible <rel>`, `file <rel>`.

## State transitions of a row's review
none -> (reviewer fills) signed -> (fingerprint changes) needs-review=changed with review columns cleared.
