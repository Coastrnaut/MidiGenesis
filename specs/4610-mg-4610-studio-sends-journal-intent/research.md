# Research: MG-4610

The decisions about task sends moved to MG-4789 (text in commit 4cb6e1dc69).

## Claude Code route (2026-12-25)

- Decision: an intent line in `intents.jsonl`, not a journal entry. Rationale: `recordIntent` needs a task and a writable song store
  (src/workspace/request_journal.cpp:487); a verb send has neither for sure. Alternative: a hidden task per send (rejected as before).
- Decision: a second file. Rationale: `studio proof-d` refuses `calls.jsonl` with another schema (src/cli/studio/studio_proof_d.cpp:110). Alternative: an
  open line in `calls.jsonl`, as the API route does (rejected: older versions of the studio read that file, too).
- Decision: the line is the last step before the start. Rationale: every refusal comes earlier, so an open line nearly always means a start.
- Decision: a named lock tells "running" from "died". Alternative: process id and start time (rejected: harder to get right on three systems).
- Not covered: Claude Code sends of the factory. Their attempt record says `sending` before the start, and `recoverSending` handles them.

## Reader's report and lead decisions (2026-12-25)

- Decision: an unsaved song's line goes into `studio-song`. Rationale: its id is lost after a crash, so nobody would look into its folder. Alternative: search
  all project folders for such lines (rejected: slower, and more to go wrong).
- Decision: `reply_saved`, a new field. Rationale: `reply_kept` is a word already (src/qt/claude_cli_provider.cpp:120).
- Decision: the shared append of MG-4774. Rationale: `appendDurable` leaves locking to its caller, and two windows share `studio-song`.
- Decision: calls in `studio-song` are named once per run of the studio, at its start. Alternative: at every song opening, too (rejected: the same box again and
  again).
