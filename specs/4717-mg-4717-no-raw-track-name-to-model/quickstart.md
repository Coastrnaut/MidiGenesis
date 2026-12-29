# Quickstart: MG-4717 validation

Prerequisites: a slot built with the agent Ninja preset (CLAUDE.md, slot rules).

1. Build the test programs through the build token: `fsd_same_call` (US1, US2) and the core test program that holds the
   US4 privacy case (T020: `mg4717_shared_name_cut_check` in `mg_core_tests`, `tests/ai/privacy/`, beside `payload_guard_check`):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release --target fsd_same_call mg_core_tests -j 5`
2. Run the feature's tests through the test token (the `fsd_same_call` slots, registered as `fullsong.*`: the existing MG-3817/3818 cases and the new `fullsong.raw_name_*` cases for US1/US2; and the US4 core case):
   `cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -DPOOL=test -- ctest --preset agent-ninja-release -R "fullsong\.(fsc_|fsd_|issue_text|repair_turn_location|raw_name)|core\.mg4717_" -j 8 --timeout 900`

Expected:

| Case | Expect |
|------|--------|
| duplicate "Velvet" x2 | chains b, c: `track`, `task`, window lines say `track at position 1 (counted from 0)`, `track1@...`; 0 x "Velvet" in every chain |
| "Harbour" renamed "Quay", id kept | 0 x "Harbour"; words "Quay" (chains b, c), aliased in chain a |
| "Harbour" renamed, id gone | `the window's track`, `track@...`; 0 x "Harbour", 0 x "Quay" |
| "Jo" | 0 "Jo" (words split at `_` too); `track at position N (counted from 0)` used |
| duplicate name with line break and control character | 0 raw or JSON-escaped name, no line break from it; position words |
| unique "Song for Greta", withheld; shared with the term "Greta" | 0 `greta` and 0 `song_for_greta` in any form; `task` = `track<i>@...` |
| unique private-marked "Secret Choir" | route refused, 0 requests; direct formatter call with an entry naming it: 0 x "Secret Choir" |
| unique plain names (3+ characters, no marks) | lines and the `track` field identical to before (SC-003); `task` = `track<i>@...` |
| every attempt | `task` matches `^track[0-9]*@[0-9]+-[0-9]+$` |
| id 7 (cut at 61 bytes): 70-byte shared names with "Rosalind" at byte 56 and at byte 58; a name with a control character, 62 bytes after cleaning, term at byte 54; a secret across the cut; "Song_for_Greta" shared with the term "Greta" | 0 prefixes of 3+ characters (words split at `_`); the answer maps back (SC-005); preview bytes = sent bytes |
| 70-byte shared name with no listed term or secret | outbound bytes identical to before (cut between letters, `#<id>` ending kept; SC-003) |
| two cut shared names whose safe forms collide | the second gets the next ` #n` ending, never the default form (FR-011) |
| `repairIssueTextSha256` | new value, equal to the test's constant |
| a mocked run with and without tool use (`fullsong.fsc_window_names`) | each accepted note names a request or tool answer of its own window; no row under window 0; one form of a window's name in all files; a checkpoint without the version of the request text, or with another one, is refused (exit 2) and sends nothing, with one window not started |
| user names "Max", "Mark", "Grace", "Lane" (`core.mg4717_own_names`) | tool names, descriptions and field names of every role unchanged; "Song_for_Max" and the shared tracks "song_for_max" and "max" (as a JSON key) replaced; the answer leads back; `MAX_LEAP` unchanged where MGL or its grammar is sent, "Max" in a lyric, a title and a file name replaced |
| a default run with the old task names put back (`fullsong.fsa_resume_identity`) | the request hash captured before this feature |
| marked song (`fullsong.raw_name_private_mark`) | the refusal has the code `private.part` |

Keep the logs in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-4717/` (names in plan.md, Testing): append `2>&1 | tee <log>` to
each command above.

See `contracts/window-place.md` for the exact words and `research.md` R5 for the audit.
