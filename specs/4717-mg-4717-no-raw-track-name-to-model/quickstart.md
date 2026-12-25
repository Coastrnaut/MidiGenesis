# Quickstart: MG-4717 validation

Prerequisites: a slot built with the agent Ninja preset (CLAUDE.md, slot rules).

1. Build the test programs through the build token: `fsd_same_call` (US1, US2) and the core test program that holds the
   US4 privacy case (T020: `mg4717_shared_name_cut_check` in `mg_core_tests`, `tests/ai/privacy/`, beside `payload_guard_check`):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target fsd_same_call mg_core_tests -j 5`
2. Run the feature's tests through the test token (the `fsd_same_call` slots, registered as `fullsong.*`: the existing MG-3817/3818 cases and the new `fullsong.raw_name_*` cases for US1/US2; and the US4 core case):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "fullsong\.(fsd_|issue_text|repair_turn_location|raw_name)|core\.mg4717_shared_name_cut" -j 8 --timeout 900`

Expected:

| Case | Expect |
|------|--------|
| duplicate "Velvet" x2 | outbound bytes: 0 x "Velvet"; window line says `track at position N (counted from 0)` |
| "Harbour" renamed "Quay" in the snapshot | 0 x "Harbour", 0 x "Quay"; `the window's track` when the id is gone |
| "Jo" | 0 whole-word "Jo"; `track at position N (counted from 0)` used |
| name with line break and control character | cleaned sent name; no raw line break |
| private-marked "Secret Choir" | route refused, 0 requests; direct formatter call: 0 x "Secret Choir" |
| unique plain names (3+ characters, no marks) | lines and request bytes identical to before (SC-003) |
| 70-byte shared name, "Rosalind" at byte 60, and a secret across byte 64 | 0 whole-word prefixes of 3+ characters; the answer maps back (SC-005) |
| 70-byte shared name with no listed term or secret | outbound bytes identical to before (cut between letters, `#<id>` ending kept; SC-003) |
| two cut shared names whose safe forms collide | the second gets the next ` #n` ending, never the default form (FR-011) |
| `repairIssueTextSha256` | new value, equal to the test's constant |

Keep the logs in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/` (names in plan.md, Testing): append `2>&1 | tee <log>` to
each command above.

See `contracts/window-place.md` for the exact words and `research.md` R5 for the audit.
