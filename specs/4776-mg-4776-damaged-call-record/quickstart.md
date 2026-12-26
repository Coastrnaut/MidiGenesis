# Quickstart: MG-4776

Run in the work copy with the developer environment and the token wrappers of CLAUDE.md. All tests use a scripted provider and their own temporary folder.

| Scenario | Test | Expected |
|---|---|---|
| Resend line cut at every character | `core.api_verb_route`, case `damaged_record` | nothing sent or reserved; line 2 named |
| Next send after half a line | same | its records can be read; the number isn't taken twice |
| Damage before the open line | same | the resend goes |
| Key used by another window | same | refused; the reserved amount is let go |
| Lock until the open line is written | same | no other window gets in |
| Notice texts | `core.api_verb_route`, case `reopen_notice_text` | see [the contract](contracts/damaged-call-record.md) |
| Status line | Qt test `test_api_verb_route`, offscreen | the sentence alone and beside a count |

Single case: `mg_core_tests api_verb_route_check damaged_record`.

Plants: apply one patch of `C:/GIT/MidiGenesis-tmp/w-4774/plants/4776-P*.patch`, build, run the test named in the plan, see it red, take the patch back.
