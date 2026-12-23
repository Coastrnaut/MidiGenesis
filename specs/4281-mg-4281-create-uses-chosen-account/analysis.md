# Analysis: MG-4281

Read across spec.md, plan.md and tasks.md on 2026-12-23, before the code was written.

| ID | Kind | Severity | Where | Finding | Done |
|---|---|---|---|---|---|
| E1 | Coverage | HIGH | FR-001, T003 | Vary, Regenerate and Revise with AI had no test of their own | test `region_action_uses_chosen_account` added to T003 |
| E2 | Coverage | MEDIUM | US2 scenario 2, T006 | an unreadable file was covered only by an empty one | test `unreadable_key_file_refused` added to T006 |
| E3 | Coverage | MEDIUM | FR-007 | no task checked that a message holds no key and no full path | check added to T006 |

Coverage: FR-001 T003-T005; FR-002 T006-T008; FR-003 T006, T007; FR-004 T004, T006; FR-005 T003, T004; FR-006 T009-T011;
FR-007 T006; FR-008 T003, T006, T009, T012; SC-001 T003; SC-002 T006; SC-003 T009; SC-004 T013. No requirement without a task, no
task without a requirement, no conflict with the constitution (principles II, III, V, VII).

## Converge (2026-12-23, read from the code; nothing is built or run yet)

Lines are those of commit acc286fa98. Tests are slots of `tests/gui/test_mg4281_create_account.cpp`. Shown: C = `src/gui/ai_connection.cpp`, P = `src/gui/panels.cpp`.

| Item | Met by | Test |
|---|---|---|
| FR-001 | C:292 takes the key from P:1257; the choice is worked out at P:1233 | chosenAccountUsed, firstAccountUsed, credentialManagerChoiceUsed, regionActionUsesChosenAccount |
| FR-002 | C:265 before the kept chain, C:922 and C:937 for the API session, C:490 for the region actions | missingKeyFileRefused, emptyKeyFileRefused, unreadableKeyFileRefused, accountNotInFileRefused, rejectedAccountsRefused |
| FR-003 | P:1242 | the same; each checks account, file name, reason and "no other key was used" |
| FR-004 | P:1257 gives no key when the choice cannot be used; the Create page sets no account failover | the same; removedStoredKeyRefused |
| FR-005 | P:1257 reads the choice at every send, so the chain and its counts stay | switchHoldsForNextRequest |
| FR-006 | `src/qt/claude_connect_service.cpp`:97; P:980 applies it in the open window; the existing undo restores it | connectSelectsPastedKey, connectUndoneKeepsChoice |
| FR-007 | P:1242 uses the file name only; tests compare owners, not keys | every refusal test |
| FR-008 | the tests ask through the window's Create flow | patches planted-4281-other-account, planted-4281-silent-fallback |
| SC-001 | as FR-001 | the tests of FR-001 and FR-005 |
| SC-002 | as FR-002, FR-003 | the tests of FR-002 |
| SC-003 | as FR-006 | connectSelectsPastedKey |
| SC-004 | the path without a key file is unchanged | credentialManagerChoiceUsed; gap until the existing tests have run (T013) |
| US1 scenarios 1 to 4 | as FR-001, FR-005 | chosenAccountUsed, firstAccountUsed, credentialManagerChoiceUsed, switchHoldsForNextRequest |
| US2 scenarios 1 to 3 | as FR-002 | missingKeyFileRefused; emptyKeyFileRefused and unreadableKeyFileRefused; accountNotInFileRefused |
| US3 scenarios 1 and 2 | as FR-006 | connectSelectsPastedKey, connectUndoneKeepsChoice |
| Edge cases | as above | credentialManagerChoiceUsed, removedStoredKeyRefused, rejectedAccountsRefused (extended by T014) |

One gap found: two edge cases had no test (T014, now written). Open: red on the old code, green on the fix and the two planted
faults, all three only after the lead's build go.
