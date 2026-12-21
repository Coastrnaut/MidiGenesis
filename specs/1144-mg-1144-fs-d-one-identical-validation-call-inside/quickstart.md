# Quickstart: validating FS-D (MG-1144)

Predecessor names (T001, 2026-12-20, main 0a833f87ce): MG-1133's per-attempt bound N is `--tool-turns` (FullsongOptions
`toolTurns` in tests/tools/real_validation.cpp), handed to the workflow as `FullSongOptions::toolLoop.maxIterations`
(T arm, and now P+); the shared and T-only sentences are `kFullsongCheckShared` and `kFullsongCheckToolsOnly` in the
same file. MG-1127, MG-1133 and MG-1101 are on main.

Prerequisites: MG-1127 (mock adapter, transport spy), MG-1133 (bound N, matched prompts) and MG-1101 (final turn) are
merged; agent Release build in the slot (`agent-ninja-release`) through the build token. Mock only: no key file, no
provider, 0 sends. Pauses during quiet windows; never touches the frozen bin-root.

Run (from the slot root, through the test token):
`ctest --preset agent-ninja-release -R "^fullsong\.fsd_" --timeout 900`

Test per case (one program tests/qt/fs/fsd_same_call.cpp, one ctest per slot): cases 1-2
`fullsong.fsd_same_call_both_arms`; 3-5 `fullsong.fsd_plan_feedback`; 6 `fullsong.fsd_formatter` and
`fullsong.fsd_strict_options`; 7 `fullsong.fsd_matched_requests`; 8 `fullsong.fsd_planted_negatives`; 9
`fullsong.fsd_strict_options`; 10 `fullsong.fsd_defaults` (plus the unchanged fullsong.fsa_*, fsb_*, fsc_* tests).

Cases the test checks (each must hold; each planted negative must fail):
1. 2-window mock form, script `fsd_invalid_then_valid`, arms P, P+, T: `validation_calls == drafts` per window in all
   3 arms (SC-001); P+ uses 2 requests in the attempt, the second carrying the feedback turn; spy 0 sends.
2. Byte equality of issue lines for the invalid draft across route record, P+ feedback turn and `window_check_draft`
   (SC-002, US1 AS2).
3. `fsd_25_issues`: feedback turn holds exactly 20 lines in sorted order; `issues_total` = 25 in `result.json`.
4. `fsd_all_invalid`: P+ sends at most N requests per attempt, then the next repair attempt with codes-only text.
5. Accepted first draft in P+: one request, no feedback turn.
6. `issueTextFormatSha256()` equals the frozen constant; `--issue-text-sha256` with another value exits 7, 0 sends.
7. Extended C7: first request of every attempt byte-equal across P, P+, T after removing `tools`, the T-only sentence
   and P+ feedback turns (SC-004).
8. Planted negatives (SC-003): arm-specific `draftValidator` for T → fails naming the arm; changed line format →
   hash mismatch; changed feedback sentence → constant mismatch.
8a. `fullsong.fsd_location`: the request really sent in P+ and T's check result as sent name the place of both wrong notes;
   P+ also holds the rejected draft (SC-007).
8b. `fullsong.fsd_record`: outcome and issue lines per draft, equal in the 3 arms, also for an answer that is not JSON; the
   final song hash does not depend on the rejected drafts (SC-008).
9. `--variant maybe` and `--check-draft-metric maybe` exit 2 with 0 sends (SC-005); `--check-draft-metric no` gives a
   tool result with only `accepted`, `outcome`, `issues`.
10. Default run (no new options, P and T): requests and `result.json` equal the recorded pre-feature constants (SC-006).

Then the targeted suites (cycle-time rule 2): `^(governance|docs)\.`, `^fullsong\.`, the CLI/studio suites touched.
