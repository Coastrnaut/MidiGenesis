# Quickstart: MG-4717 validation

Prerequisites: a slot built with the agent Ninja preset (CLAUDE.md, slot rules).

1. Build the test program through the build token:
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target fsd_same_call`
2. Run the feature's tests through the test token:
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "fsd_same_call|fullsong\.(repair_turn_location|raw_name)" -j 8 --timeout 900`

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
| `repairIssueTextSha256` | new value, equal to the test's constant |

Keep the logs in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/` (names in plan.md, Testing): append `2>&1 | tee <log>` to
each command above.

See `contracts/window-place.md` for the exact words and `research.md` R5 for the audit.
