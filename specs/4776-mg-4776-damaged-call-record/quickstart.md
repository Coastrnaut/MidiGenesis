# Quickstart: MG-4776

Run in the work copy with the developer environment and the token wrappers of CLAUDE.md. All tests use a scripted provider and their own temporary folder.

| Scenario | Test | Expected |
|---|---|---|
| Resend line cut at every character | `core.api_verb_route`, case `damaged_record` | nothing sent or reserved; line 2 named |
| Next send after half a line | same | its records can be read; the number isn't taken twice |
| Damage before the open line | same | the resend goes |
| Key used by another window | same | refused; the reserved amount is let go |
| Lock until the open line is written | same | no other window gets in |
| Record can't be read, or is missing | same | nothing sent or reserved; the file is named; goes again after the person's step |
| Two programs send at once | `core.shared_log`, case `api_calls` | 50 different numbers |
| Kept title | `test_mg4207_session_record` | gone with the records; in no archive or backup |
| Notice texts | `core.api_verb_route`, case `reopen_notice_text` | see [the contract](contracts/damaged-call-record.md) |
| Status line | Qt test `test_api_verb_route`, offscreen | the sentence alone and beside a count |

Single case: `mg_core_tests api_verb_route_check damaged_record`.

Plants: apply one patch of `C:/GIT/MidiGenesis-tmp/w-4774/plants/4776-P*.patch`, build, run the test named in the plan, see it red, take the patch back.
