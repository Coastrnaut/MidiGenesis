# Evidence: repository false positives for glued key forms (MG-1031b T001)

Searched 2026-12-10 on commit 19cd0f452 of round8/mg-1079b-followups (before the code change), tracked files only, with
`git grep -P` (Perl regex, the scanner's body characters and minimum lengths).

| Form | Search | Files | Matches | Review |
|------|--------|-------|---------|--------|
| GitHub/AWS/Slack glued after a key character (redacted by FR-001) | `[A-Za-z0-9_-](gh[pousr]_[A-Za-z0-9]{20}\|AKIA[0-9A-Z]{16}\|xox[abprs]-[A-Za-z0-9-]{10})` | 0 | 0 | nothing to review |
| generic sk- after - or _ (redacted by FR-002) | `[-_]sk-[A-Za-z0-9_-]{20}` | 0 | 0 | nothing to review |
| generic sk- after a letter or digit (stays unredacted) | `[A-Za-z0-9]sk-[A-Za-z0-9_-]{20}` | 20 | 36 | all words, no key: `ask-and-proposal-command` x12, `isk-full-and-access-fail` x11, test names `mask-connect-bearer-*`, `ask-cred-bearer-*`; redacting them would be false positives, so FR-002 excludes this form |

Unglued third-party forms (already redacted before this feature) occur in 2 files, both planted fake test values:
`tests/core_standalone/r6_tool_result_redaction_check.cpp` (4 lines), `tests/r6/operator/transcript/transcript_redaction.cmake` (1 line).

The last row was 28 matches in 17 files when first searched (clarification, before this feature's spec folder existed);
the 8 extra matches in 3 files are this feature's and MG-1079b's own spec text quoting those words. After T003 the first
two searches also match the planted fake keys of `tests/core_standalone/secret_scan_check.cpp` (test values only).
