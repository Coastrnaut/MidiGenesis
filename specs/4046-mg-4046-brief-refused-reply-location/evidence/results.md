# MG-4046: test run and planted faults

22 December 2026, Windows, Release. The programs were built from a local test branch: main, the lock features of the same day and switches for the
planted faults (`MG_PLANT`), which are not on this branch. Without a switch the programs run as built from the branches. feat/locks-central was in
it at ae6205cfea, feat/locks-follow-up at df8baf8c6c.

## Tests

The tests of quickstart.md, no switch.

| Test | Result | Seconds |
|---|---|---|
| `backlog.mg4067.ac01_complete_reply_kept` | passed | 3.30 |
| `backlog.mg4067.ac02_cancel_keeps_unused` | passed | 4.84 |
| `backlog.mg4067.ac03_cut_off_saves_stream` | passed | 3.37 |
| `test_claude_cli_mg4067_reply_kept` | passed | 7.09 |
| `test_proof_e_gui` | passed | 4.32 |
| `test_verb_reply_kept` | passed | 10.94 |

## Planted faults

Each fault was switched on for one run of the tests that have to catch it, and was off again afterwards. "Rows" are the data rows of a
test function that failed; the first failing assertion is quoted.

| Fault | What is changed | For | What failed | First failing assertion |
|---|---|---|---|---|
| 4046a | the location is left out of the message | AC-1 | `everyReplyOfASendIsListed` | 'panel.statusText().startsWith("Nothing was kept (") && panel.statusText().endsWith(' ' + last)' was false (Nothing was kept (proof_e.repair_declined). It is not resent; Write again for a new run.) |
| 4046a | the same | AC-1 | `failedOrStoppedSendWithText` | 'panel.statusText().endsWith(' ' + savedIn(t->file(1)))' was false (The AI brief was not used (proof_e.send_failed): the backend refused or failed the brief send; nothing is rese) |
| 4046a | the same | AC-1 | `privatePartsRemoved` | 'panel.statusText().endsWith(words)' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046a | the same | AC-1 | `savedReplyThatIsGone` | 'panel.statusText().endsWith(' ' + kUnsaved) && !panel.statusText().contains("call-1")' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046a | the same | AC-1 | `longPathWraps` | Actual (panel.statusText().contains("folder-number-5")): 0; Expected (saved) : 1 |
| 4046a | the same | AC-1 | `briefReplyIsNamed` (3 rows: Claude API; Claude Code; Claude API, window for a new song) | 'text.startsWith("The AI brief was not used (brief.") && text.endsWith(lastWords(files[0]))' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046a | the same | AC-1 | `unsavedBriefReply` | 'text.startsWith("The AI brief was not used (") && text.endsWith(" The reply could not be saved.")' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046a | the same | AC-1 | `stoppedCodeSendKeepsThePlace` | 'text.endsWith(end)' was false (The AI brief was not used (proof_e.send_cancelled): the brief send was cancelled after it started; it is never) |
| 4046b | the path is shown without a look at the file | AC-2 | `savedReplyThatIsGone` | 'panel.statusText().endsWith(' ' + kUnsaved) && !panel.statusText().contains("call-1")' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046c | a reply without a file is passed over in silence | AC-2 | `everyReplyOfASendIsListed` | 'panel.statusText().startsWith("Nothing was kept (") && panel.statusText().endsWith(' ' + last)' was false (Nothing was kept (proof_e.repair_declined). It is not resent; Write again for a new run.) |
| 4046c | the same | AC-2 | `savedReplyThatIsGone` | 'panel.statusText().endsWith(' ' + kUnsaved) && !panel.statusText().contains("call-1")' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046c | the same | AC-2 | `unsavedBriefReply` | 'text.startsWith("The AI brief was not used (") && text.endsWith(" The reply could not be saved.")' was false (The AI brief was not used (brief.reply_invalid): the reply is not one JSON object and nothing else. It is not ) |
| 4046c | the same | AC-2 | `stoppedCodeSendKeepsThePlace` | 'text.endsWith(end)' was false (The AI brief was not used (proof_e.send_cancelled): the brief send was cancelled after it started; it is never) |
| 4046d | the panel is not told that the stopped send had a whole reply | FR-004 | `stoppedCodeSendKeepsThePlace` | 'text.startsWith(reply == Reply::None ? "The AI brief did not arrive (" : "The AI brief was not used (")' was false (The AI brief did not arrive (proof_e.send_cancelled): the brief send was cancelled after it started; it is nev) |
| 4046e | the route does not say that the stopped send had a whole reply | FR-004 | `cancelKeepsUnused` | 'out.stoppedWithReply' was false |

## Added after the first reading

A reply of Claude Code that was complete when the person stopped the send, but could not be saved, was not mentioned at all. Faults 4046d (the panel is
not told) and 4046e (the route does not say it) hold the correction from both sides. `backlog.mg4067.*` are the tests of the route.

## Logs

The programs came from the local branch `wip/locks-all` (never pushed). The logs do not hold its commit; it was worked out on 23 December from the
branch's reflog and the times of the builds and logs. Every row of the tables above was compared with these logs and stands in them. They were
copied to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/` with a SHA256SUMS file.

| Log | What | Written | Commit of `wip/locks-all` |
|---|---|---|---|
| `normal.log` | the tests | 22 Dec 23:43 | `deab0bb371` |
| `plant-4046a.log` | planted fault 4046a | 22 Dec 23:52 | `deab0bb371` |
| `plant-4046b.log` | planted fault 4046b | 22 Dec 23:52 | `deab0bb371` |
| `plant-4046c.log` | planted fault 4046c | 22 Dec 23:52 | `deab0bb371` |
| `plant-4046d.log` | planted fault 4046d | 22 Dec 23:52 | `deab0bb371` |
| `plant-4046e.log` | planted fault 4046e | 22 Dec 23:52 | `deab0bb371` |
