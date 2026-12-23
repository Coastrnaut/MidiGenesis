# Research: MG-3908

- **R1 Usage label rule.** Decision: a label line is a trimmed line starting with "Current session" or "Current week",
  or whose first word is "usage" (any case; then end of line, a space or ':'). Rationale: Claude Code's report and its
  transient no-figure states carry a "Usage" heading (the MG-3773 planted transient and busy reports do too), while a model
  reply to "/usage" is prose whose first word is not "usage" ("/usage" starts with a slash). Alternatives: only the two
  "Current" labels (rejected: transient reports without figures would stop being retried); any line containing "usage"
  (rejected: model prose about /usage would be retried).
- **R2 Arguments.** Decision: exactly `-p /usage` (Music, CLI 2.1.353: the extra flags turned it into a model prompt).
  The MG-3774 argument check (one `-p`, followed by exactly `/usage`) already accepts this.
- **R3 No retry.** Decision: the factory retry loop's condition (`code == cli.usage.reader_failed`) excludes the new code;
  only the pause note is added. The studio route has no retry.
- **R4 Counting starts.** Decision: the fake appends one line per start to `FAKE_CLAUDE_COUNT`; the record file is
  overwritten per start and cannot count.
- **R5 No network.** Decision: the tests set `MG_NO_LIVE_CALLS=1` so only the planted stand-in can start; the reader holds
  no network code (QProcess only).
