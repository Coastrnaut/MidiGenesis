# Converge: MG-4478

Record of the speckit-converge run of 2026-12-28 (T011) on feat/mg-4721-album-export-safe-g12, after the second outside
reading and its spec round (3b33bba060). Nothing was built or run for this record. The logs named are in
MidiGenesis-tmp/spec-handover/mg-4721/.

## Result

Converged: no new findings, so tasks.md was left unchanged. The remaining work is task T010 (plants p28 and p29 apply
cleanly, t009-apply-check.log, but were not run red; that needs the owner's yes). Checked: FR-001..FR-006 (with (e) ALB-S5),
SC-001..SC-003, US1-US2 scenarios, the edge cases (ALB-S5 included), research and Constitution I-VII (the shared rule
`notAsWritten` lives in the Qt-free core). No contradicting or unrequested code was found.

## Requirements

| Item | Entry point (src/cli/studio/studio_album_export.cpp) | Test (tests/cli/studio/album_export/studio_album_export_check.cpp) | State |
|---|---|---|---|
| FR-001 | the old manifest's files[] read; `mg::notAsWritten` limited to the names this export writes; a file in other letter case that is the same file (`fs::equivalent`) counts as changed | ALB-S1, ALB-S5 | passes (green-findings.log; ALB-S5 red in red-findings.log before bf9b1a1734) |
| FR-002 | the refusal `studio.output.exists`, exit 7, sorted names, up to three and "and <N> more", dry run included | ALB-S1 (one and two files, dry run) | passes |
| FR-003 | `replace_changed` parameter (schema) and `--replace-changed` option; only the named changed files go through | ALB-S3 (CLI and JSON) | passes |
| FR-004 | unchanged files replaced; files the export does not write (`mix.wav`) left alone and not named | ALB-S2 | passes |
| FR-005 | the shared rule `notAsWritten` (src/core/written_folder.cpp) | ALB-S1..S5 | holds |
| FR-006 | the five planted cases | ALB-S1..ALB-S5 | (a)-(e) pass in core.r6_studio_album on Windows ((e) not yet on macOS); plants p28 and p29 not run (T010) |

## Owner wording (contracts/album-export-changed-files.md)

- one changed file (`studio.output.exists`): "'<name>' changed since the last export and was kept; nothing was written. Name
  it with --replace-changed to replace it"
- several changed files: "'<name>', '<name>'[, '<name>'][ and <N> more] changed since the last export and were kept; nothing
  was written. Name them with --replace-changed to replace them"
- ALB-S5 and ALB-S4 reuse these sentences; no new words.

## Open items

- T010: p28-name-only (expected red ALB-S1) and p29-option-ignored (expected red ALB-S3) are written and apply; not run.
- ALB-S5 is compiled only on Windows and macOS (`#if defined(_WIN32) || defined(__APPLE__)`); on Linux it is absent, not
  skipped, and prints nothing. It passed on Windows in green-findings.log and green-mac2.log (a Windows run at af7254f354,
  named after the Mac findings it answers). It has no macOS run yet: the Mac last built 723199c306, before ALB-S5 existed.
