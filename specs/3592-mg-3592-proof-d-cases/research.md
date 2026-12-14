# Research: MG-3592

## R1 Proving zero calls
- Decision: the test passes the fake program by absolute path through the studio CLI settings, clears PATH of any
  `claude`, and counts program starts through the provider's start hook; any start other than the fake fails the case.
- Alternatives: trusting configuration (rejected: Codex asks for a proof, not a setting).

## R2 Expected bytes
- Decision: expected_request.txt holds the exact transmitted text; line endings LF; compared byte for byte; a mismatch
  prints the first differing line.

## R3 Cap accounting
- Decision: the record command reads the durable proof budget (MG-3588 FR-018) and lists D's sends against its share
  of 4 and the budget's total against 24 (D 4, B 6, E 4, C 10; Codex ruling 9ede3ea1b item 2). Captured cases never
  appear in the budget.

## R4 Live record source
- Decision: built from the project's provider audit (MG-3588 call records, mg.claude_cli.cell_record/1) and candidate
  records (mg.candidate/2); replies stay in the run folder; only hashes are committed.
