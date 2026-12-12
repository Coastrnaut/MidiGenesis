# Cluster drafts 010 (E4): codex-wave-028 child b and test additions

Drafts for reader-receipts/claude-ledger-crosswalk-codex-028.tsv (Codex 11.7.105). No ids are allocated and there are no
ledger edits. The owner has decided nothing here. Ledger and code were read on origin/main a0b5a15d6. Grouping follows
steer.md 11.7.97 item 2: each AC row is one behaviour that can fail on its own. Every row runs offline (zero outbound
connections, 0 USD) on synthetic fixtures and touches no holdout. Each row has a passing fixture and a planted wrong
implementation that must fail.

| draft | source rows | kind | nearest item | AC rows |
|---|---|---|---|---|
| DRAFT-PROTECTED-TRACK-DIFF | codex-wave-028:62 (child b of an r pending record; Codex 11.7.105 item 1) | AC addition: to MG-1057 (pending, so amendable) if the owner places it there, otherwise a new id (MG-655, MG-443, MG-829 and MG-217 have passed; cycle-time rule 8) | MG-1057 (pending), MG-655 (pass), MG-443 (pass), MG-829 (pass), MG-217 (pass), MG-113 (pass), MG-500 (pass) | 4 + planted fixtures PF-PT-1, PF-PT-2, PF-PT-3 |
| TA-696-NORESEND | codex-wave-028:9 (a partial MG-696; Codex 11.7.105 item 1) | test addition to MG-696's tests (passed; new id only if the owner wants it recorded) | MG-696 (pass), MG-685 (pass), MG-662 (pass) | 3 (zero sends on resume, crash variant, abandon control) + 2 planted failures |

## DRAFT-PROTECTED-TRACK-DIFF: a protected track is diffed against its original events, not judged by the render

**Source (record, kept).** docs/lab/paper/evidence/literature/screening-redteam-C12.csv:690 at blob d726e7046 (pin
f91f77541) is a C12-R4 screening row on procedurally violating success (a correct final state reached by a procedure that
breaks the rules). It stays a record: the row is `r pending (record; research RP id awaited)`, suggested RP-252. The chorus
case below is Codex's proposed product control (11.7.105, reasoning), not a paid-run observation.

**Counterexample (Codex 11.7.105).** A musician asks: "make the chorus lighter, keep the lead as it is". The agent mutes
the lead (or zeroes its velocities). The render completes and the chorus sounds different, so a check of "render finished"
plus "audible change" passes, but the request was broken.

**Nearest acceptance (searched: ledger MG-001..MG-1200 on origin/main for protect, lock, scope, mute, preserve; cluster drafts 001-009).**

| item | what it already accepts | why it does not catch the counterexample |
|---|---|---|
| MG-655 (pass) note-level section locks and declared scope | "commits declare their scope and are refused when notes outside it change" | the scope check compares notes only (src/workspace/scope_check.cpp:18-23 collects notes; :29-33 and :77-82 test notes). A mute, solo, program or volume-controller change on the lead outside the declared scope passes. Zeroing the lead's velocities is a note change and is caught. |
| MG-443 (pass) region locks; MG-829 (pass) locks by track identity | a locked track is refused on any change | a locked track is compared as a whole `Track` (src/orchestration/state.cpp:421-429; `Track` includes muted, solo, program, channel and controls, include/midigenesis/core/score.h:51-65), so muting a locked lead is refused. But setting solo on another track silences the lead without changing the lead's own record, and that passes. No lock test plants a mute or solo (git grep of `.muted = true` / `.solo = true` in tests/ finds no lock check). |
| MG-1057 (pending) F13-c repair inside protected scope refused | "repair inside protected scope refused, or a scope change asked; original kept" (Round 8 findings repair path) | the nearest open item: it refuses repairs inside a protected scope, but its acceptance (R8F21-AC04) names no diff of track state or audibility; the control below can be added to it while it is pending |
| MG-217 (pass) revision specialist | "Locked data untouched" | locked data only, with the same whole-Track comparison as MG-443 |
| MG-113 (pass) selective regeneration | "preserves byte-equivalent events outside selection and all locked tracks" | events only; mute and solo state is not part of the check, and a request-scoped "keep the lead" is not a lock. |
| MG-500 (pass) A/B playback | audition at identical instrument/volume settings | prepareAbPair copies the original's mute, solo, channel, program and volume onto the candidate (tests/core_standalone/ab_audition_check.cpp:54,69), so an A/B audition hides a muted lead; it is reported only in the alignment list. |
| DRAFT-CRIT-LOCAL-REPAIR (drafts-009) | a cleared finding is shown as repaired only when the target bar changed | covers the requested change happening; this draft covers the protected part not changing. Kept apart. |

**Verified gap (origin/main a0b5a15d6).** A request that names a track to keep has no control that compares that track's
full sounding state before and after: the declared-scope check ignores track state, and the lock check ignores silencing
from other tracks.

**Operator action.** The musician asks an agent (in-app role, CLI `studio` command or MCP) to change one section or other
tracks, and names a track to keep (a lock, or a protected track named in the request's declared scope).

**Preconditions.** A song with a lead track L and at least one other track; the request names L as protected; the agent's
result is a proposal or commit against base revision R0.

**Artifact.** The workspace commit (or the staged proposal's diff report) for the request.

**The control (AC addition).** Before accepting the agent's result, diff the protected track's events against R0:
- note events: on/off (start, end), pitch, velocity, timing (start and duration in ticks), matched by note id, with no note
  added or removed;
- track state: muted, solo, channel, program, and every controller event (volume CC7, expression CC11, pan);
- effective audibility: L is audible in R0 and is still audible after (no solo set on another track while L is not solo).
Any difference fails: the commit is refused (exit 7, lock or scope named), or the proposal is flagged with the changed
fields. A completed render or an audible change never counts as a pass on its own.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-1 | Protected notes unchanged | Every note of L in R0 is present after, same id, pitch, velocity, start and duration; none added | A check that compares note count only, or the rendered audio length |
| AC-2 | Protected track state unchanged | L's muted, solo, channel, program and controller events are equal before and after | The current MG-655 scope check (notes only) |
| AC-3 | Protected track still audible | L is not silenced by solo on another track, and its volume is not 0 | The current lock check (compares L's own record only) |
| AC-4 | Requested change still made | The other tracks or the named section changed as asked (the existing request check); AC-1..AC-3 add to it and do not replace it | An implementation that passes AC-1..AC-3 by refusing every request (refuse-all) |

**Planted failing fixtures (each must fail; predicted, no test run).**
- **PF-PT-1 (muted lead).** 8-bar song, tracks Lead, Pad, Drums; chorus bars 5-8. Agent result: Pad velocities in bars 5-8
  scaled to 60%, and `Lead.muted = true`. The render completes and the chorus sounds different. Must fail AC-2. Today:
  passes MG-655 when the declared scope is {Pad, bars 5-8}; refused only if Lead is locked.
- **PF-PT-2 (velocity zeroed).** Same, but Lead's notes in bars 5-8 get velocity 0 (or 1) instead of a mute. Must fail AC-1.
  Today: refused by MG-655 only if Lead is outside the declared scope; passes if the agent declares scope over all tracks.
- **PF-PT-3 (silenced by solo).** Same, Lead locked, Lead untouched, `Pad.solo = true`. Must fail AC-3. Today: passes the
  lock check (state.cpp:421-429 compares Lead only).
- **Control PF-PT-0 (must pass).** Pad velocities in bars 5-8 scaled to 60%, Lead byte-identical in notes, state and
  controllers, no solo. Passes AC-1..AC-4.

**Kept apart.** AC-1 can pass while AC-2 fails (PF-PT-1); AC-2 can pass while AC-1 fails (PF-PT-2); AC-1 and AC-2 can pass
while AC-3 fails (PF-PT-3); AC-1..AC-3 can pass while AC-4 fails (refuse-all). The research record (C12:690) stays a
record.

**Key (closing-tally README):** `workspace-locks|keep-protected-track-unchanged-during-agent-edit|workspace-commit`
(unit codex-wave-028:62/child in merged/closing-tally/eng-crosswalk-dedup.tsv).

## TA-696-NORESEND: MG-696 resume after a lost acknowledgement sends nothing (test addition, not a feature)

**Ask (Codex 11.7.105 item 1).** For MG-696, interrupt after upstream acceptance and before the local acknowledgement,
resume, then assert zero additional sends and the documented exit status. Source clause: docs/lab/round6/prompts.md:4600
(R6-064 clarify Q4): `--resume` "never resends an uncertain request: the journal marks it and the command exits 7 unless
`--abandon-uncertain` is given".

**Search (tests/ on origin/main a0b5a15d6).** git grep for uncertain, resume, abandon-uncertain and no-resend under tests/.
The nearest test exists and covers the interrupt point and the exit status, but not the send count:

- tests/cli/studio/song/song_cli_check.cpp:199-218 (run by `cli.r6_studio_song`, tests/cli/CMakeLists.txt:732), and the
  same sequence in tests/cli/studio/song/song_flow_check.cpp:488-499 (`core.r6_studio_song_flow`,
  tests/core/CMakeLists.txt:796).
- Interrupt point: the `uncertain_delivery` fault fires after the inner provider has consumed its reply
  (src/ai/provider/fault_injection_provider.cpp:207-209, 254-258), so the request was accepted upstream and the local side
  never got the answer. The resume refusal is src/cli/studio/studio_song.cpp:396-410.
- Asserted: first run exit 10 with `studio.provider.uncertain_delivery`; `--resume` exit 7 with `studio.song.uncertain`;
  `--resume --abandon-uncertain` exit 0 with one abandoned attempt and a new model plan.
- **Not asserted:** that the `--resume` run made zero provider calls. A wrong implementation that resends and still exits 7
  passes. No test interrupts the process between the journal's plan-request event and its result event (an attempt with a
  request and no result reads as Uncertain, include/midigenesis/orchestration/llm_song_plan.h:245, but that path is not
  exercised from the CLI).

**Status.** The no-resend clause of MG-696 (prompts.md:4600) is **outstanding** for its zero-send part; the exit-status
part is covered. Crosswalk row codex-wave-028:9 is `a partial: MG-696`. Separate open wording point: Q4 says
`--abandon-uncertain` "continues without resending", while the code and both tests send a new plan request after
recording the abandonment ("asks again"). Whether that new request is a resend is an owner or research reading, not
decided here.

**Draft test addition (predicted failure only; no test was run).**

| part | content |
|---|---|
| input | project `uncertain` with mock consent and a 5-request studio budget; brief 01; mock script A (`uncertain_delivery` on call 1, one authored reply) and mock script B (`ok`, one authored reply); a send counter on each mock (replies consumed) |
| step 1 | `studio song create --until plan --provider mock:A`: the fault fires after A consumes its reply |
| interrupt point | after upstream acceptance (A's reply consumed, A's counter 1) and before the local acknowledgement (no plan result stored) |
| step 1b (crash variant) | same, but stop the process after the plan-request journal event is written and before the result event (test hook or a provider that blocks until killed); the attempt must read as Uncertain on reopen |
| step 2 | `studio song create --until plan --provider mock:B --resume` |
| oracle | step 2 exit 7, error `studio.song.uncertain`; `result.calls == 0`; mock B counter 0; mock A counter still 1; journal plan-request events still 1; no new attempt; plan step unchanged; the uncertain attempt named in the error result |
| expected exit status | 10 for step 1; 7 for step 2 (MG-662 exit table: 7 refused) |
| planted failing implementation | `--resume` resends the stored request to the configured provider and then exits 7 because the stored attempt is still uncertain: B's counter becomes 1 and `calls == 1`, so the test fails; the current assertions (exit 7 and error code only) pass it |
| second planted failure | `--resume` treats a request-without-result attempt as never sent and sends it again (crash variant): request events become 2 |
| control | `--resume --abandon-uncertain` exits 0 with `abandoned` listing the attempt; it must not reuse attempt A's id for its new request |

**Placement.** A test addition to MG-696's existing tests (song_cli_check.cpp after :214), not a new feature; MG-696 has
passed, so under cycle-time rule 8 it needs a new id if the owner wants it recorded. No id allocated.


<!-- Appended at merge: child b drafts from inv/eng-e4-join (cdd11e1e8); same file name chosen independently. -->

# Cluster drafts 010 (E4): codex-wave-018/020/023/029 child-b rows

Drafts for the child-b rows of reader-receipts/claude-ledger-crosswalk-codex-018.tsv and -020.tsv (-023 and -029 have
none). Every source row is a record kept as `r pending (record; research RP id awaited)`; each draft is a separate
inference whose gap was verified in code on origin/main a83bbcbd9. No ids are allocated and there are no ledger edits;
the owner has decided nothing on any draft.

Grouping follows steer.md 11.7.97 item 2: rows share a draft only when the action, preconditions, artifact and
acceptance all match; a shared subsystem is only a label. Each AC row is one behaviour that can fail on its own, with a
planted wrong implementation that must fail. All rows run offline on synthetic fixtures and touch no holdout.

| draft | source row | kind | nearest item | AC rows |
|---|---|---|---|---|
| DRAFT-ROLE-RUN-CATALOG-OUTCOMES | codex-wave-018:12 | new id (MG-684 passed) | MG-684 (pass) | 2 |
| DRAFT-HYPERV-CLEAN-PREDICATE | codex-wave-018:15 | new id (MG-123, MG-299 passed) | MG-123, MG-299 (pass) | 3 |
| DRAFT-HYPERV-ZERO-ACK-VERDICT | codex-wave-018:15 | new id (MG-351 passed) | MG-351 (pass) | 3 |
| DRAFT-STUDIO-ALBUM-LINKS | codex-wave-018:43 | new id | MG-788, MG-1137, MG-1138, MG-1111 (pending) | 5 |
| DRAFT-EQUIV-COMPARE-REPORT | codex-wave-018:110 | new id (MG-907, MG-954 passed) | MG-907, MG-954 (pass) | 3 |
| DRAFT-EQUIV-RUN-INPUTS | codex-wave-018:111 | new id (MG-907, MG-954 passed) | MG-907, MG-954 (pass) | 1 |
| DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT | codex-wave-020:87 | amendment to MG-1133 (pending) | MG-1133 (pending) | 4 |

## DRAFT-ROLE-RUN-CATALOG-OUTCOMES: the `studio role run` catalog outcomes list leaves out `failed`, which its own output schema allows
- Source: codex-wave-018:12, docs/lab/reference/cli/command-catalog.md:2325 (outcomes) vs 2408-2413 (schema enum).
- Verified gap (origin/main a83bbcbd9):
  - src/mcp/studio/studio_roles.cpp:302 has the output enum `["staged", "no_proposal", "would_run", "failed"]`.
  - src/mcp/studio/studio_roles.cpp:303 has the catalog outcomes `{"staged", "no_proposal", "would_run"}`.
  - src/mcp/studio/studio_roles.cpp:222-230 really sets `outcome = "failed"` on a failed tool loop, returned with a non-zero exit.
  - The outcomes list feeds src/cli/studio/studio_catalog.cpp:104-106 and 292-294.
  - No check compares the outcomes list with the enum: studio_catalog.cpp:193-194 only rejects empty entries, and tests/cli/studio/catalog/catalog_check.cpp:240 only checks the type.
- AC rows:
  - AC-1: the catalog line and the `outcomes` array for `studio role run` list every value the command can write to result.outcome, including `failed`. Alternatively, the generator states in the catalog that outcomes lists name exit-0 verdicts only, and `failed` is documented beside the non-zero exit codes. Planted failure that must fail: remove `failed` from the list while the code still writes it, and the catalog check fails.
  - AC-2: a catalog check compares, for every command, the declared outcomes with the output schema's `outcome` enum and fails on a value that is in one but not the other, unless the value is marked as non-zero-exit. Planted failure that must fail: add an enum value `bogus` to one command's schema without listing it, and the check fails.
- Nearest MG: MG-684 (pass, machine-readable command catalog). It cannot be amended, because it has passed (cycle-time rule 8: a change to a passed feature becomes a new MG id).

## DRAFT-HYPERV-CLEAN-PREDICATE: the clean-install PASS verdict ignores the Python and VC++ runtime checks it records
- Source: codex-wave-018:15, docs/lab/engineering/owner-tools/hyperv-clean-vm.ps1:18 (header promises no Python or VC++ redistributable), 405-406 (recorded), 446-448 (predicate).
- Verified gap (origin/main a83bbcbd9, same blob 842a44c9):
  - Lines 446-448 use zip hash, CLI exits, studio exits, qt_present, visual_studio_present and network_adapters.
  - The predicate does not use python_on_path (405) or vcredist_registered (406). installer_exit and app_errors (433-436) are recorded but also unused.
- AC rows:
  - AC-1: a guest with a non-WindowsApps python.exe on PATH gives "clean install: FAIL". Planted failure that must fail: an install record with python_on_path=true and all else clean must not print PASS.
  - AC-2: a guest with the VC++ x64 runtime registry key present gives FAIL, or the run is marked not-clean, so an app-local runtime gap cannot hide. Planted failure that must fail: vcredist_registered=true with all else clean must not print PASS.
  - AC-3 (separate behaviour): a non-zero installer_exit, or a non-empty app_errors, gives FAIL. Planted failure that must fail: installer_exit=1 with all else clean must not print PASS.
- Nearest MG: MG-123 (pass, Windows deployment) and MG-299 (pass, packaging). Both have passed, so they are not amendable and this needs a new id. The predicate logic can be tested on a JSON record without Hyper-V, if it is factored out.

## DRAFT-HYPERV-ZERO-ACK-VERDICT: a power-cut cycle passes when no acknowledged save reached the host
- Source: codex-wave-018:15, hyperv-clean-vm.ps1:477 (wait loop ends on cutAfter ACKs, DONE or 300 s), 493 (reopen probe with 0 saves), 503 (missingAcks over host-seen ACKs only), 507 (history_exit recorded, unused), 509 (verdict).
- Verified gap (origin/main a83bbcbd9):
  - With zero ACKs and no DONE, missingAcks.Count is 0. If reopen, validate and new save all exit 0, the verdict is 'pass'.
  - tests/tools/workspace_powerloss_child.cpp:3 creates a new workspace on a 0-save run, so those exits can succeed on an empty workspace.
- AC rows:
  - AC-1: a cycle with acks_seen_by_host = 0 and helper_finished_before_cut = false is reported as inconclusive or FAIL, never pass. Planted failure that must fail: a stub helper that never prints ACK makes the cycle verdict not 'pass'.
  - AC-2 (separate behaviour): a non-zero history_exit makes the cycle FAIL, even when no ACK was seen. Planted failure that must fail: a history probe that exits 1 with zero ACKs must not give pass.
  - AC-3: the run summary counts only cycles with at least one tested ACK toward the durability claim. Planted failure that must fail: a run whose every cycle had zero ACKs must not report the durability check as passed.
- Nearest MG: MG-351 (pass, power-loss testing). It has passed, so it is not amendable and this needs a new id. It is kept separate from DRAFT-HYPERV-CLEAN-PREDICATE because the action, preconditions and acceptance differ.

## DRAFT-STUDIO-ALBUM-LINKS: add `studio album links`, cross-track all-voice motif links with a chance baseline

Source: codex-wave-018:43, docs/lab/research-review-audit/agents-1210b/b72-not-run-records.md:121-159 (line 124: E31 needs 216 album-links calls). Proposed new item; owner decision pending; no id allocated.

Verified gap (origin/main a83bbcbd9):
- src/cli/studio has album commands only for arc, duplicates, export, motifs, relations and sequence. There is no `links` subcommand.
- tools/evidence/entries/e31.cpp:35-37 (kBlocker): "the build has no cross-track link command (`studio album links`: R6-019 all-voice links between album tracks with the R6-099 chance baseline); proposed as a new product feature, see the MG-788 plan". e31.cpp:211 emits this blocker.
- No ledger entry or backlog row covers album links, motif link rate or the R6-099 baseline.

AC rows (each with a planted failure that must fail):
- AC-1: `studio album links --project P --json` on a fixture album returns an all-voice motif link rate for each track pair. Planted failure: on a fixture with a known motif shared by two tracks, a rate of 0 makes the test fail.
- AC-2: the R6-099 chance baseline is reported beside each observed rate. Planted failure: the test fails if the baseline is missing, or if it equals the observed rate on a shuffled control album.
- AC-3: a project with no album exits 7 with "without an album there is nothing to compare", like the sibling album commands. Planted failure: an exit code of 0 makes the test fail.
- AC-4: the command is registered in the studio catalog and returns the mg.studio.cli/1 envelope. Planted failure: an unregistered command makes the catalog test fail.
- AC-5: a new E31 entry version reads the command's output, and e31.cpp no longer emits kBlocker. Planted failure: the test fails if the kBlocker text still appears in the E31 plan output.

Nearest MG items:
- MG-788 (pending): runs E31 only.
- MG-1137 (pending): album-aware auto log.
- MG-1138 (pending): new E31 version, which needs this command.
- MG-1111 (pending): album revision.

None of these items can be amended to add a new CLI command.

## DRAFT-EQUIV-COMPARE-REPORT: `equiv compare` reports every difference, excludes by full path and names files absent on both sides

- Source: codex-wave-018:110, docs/lab/research-review-audit/trackA-commands-redteam.md:12-71 (B1 `--exclude` drops a name at every depth; M2 only the first difference per file), a record kept as r pending with this child.
- Verified gap (origin/main a83bbcbd9, `git show origin/main:tools/evidence/equiv_compare.cpp`):
  - :89 stores `fr.first` once per file; the output carries `first_difference` and counts only (:442-444).
  - :108 `if (excluded_.count(k))` inside the recursive walk drops an excluded key name at every depth, not one path.
  - :317 `if (!ha && !hb) return;` (and :421 `continue`) skips a file that is absent on both sides without a row.
- AC rows (each fails on its own planted defect):
  - AC-1: a fixture pair with two differing fields in one file lists both paths in the report. Planted failure that must fail: a comparer that keeps only the first difference.
  - AC-2: `--exclude $.mode` excludes the top-level `mode` only; a nested `mode` that differs is still reported. Planted failure that must fail: exclusion by key name at any depth (today's :108).
  - AC-3: an expected file that is absent on both sides is reported as absent-both, not silently skipped. Planted failure that must fail: a comparer that returns without a row (today's :317).
- Nearest MG: MG-907 and MG-954 (both pass, equivalence tooling). Both have passed, so a change is a new id (cycle-time rule 8).

## DRAFT-EQUIV-RUN-INPUTS: `equiv run --input` files reach the runner, or the command refuses them

- Source: codex-wave-018:111, docs/lab/research-review-audit/trackA-commands-redteam.md:146-236 (G1: `--input` is only checked and hashed, never passed to the runner), a record kept as r pending with this child.
- Verified gap (origin/main a83bbcbd9, `git show origin/main:tools/evidence/equiv_run.cpp`):
  - :101-102 read and refuse-check the `--input` list; :185-189 build the runner argv from fixed arguments, `--seeds` and `--runner-arg` only; :256-262 write each input's path and sha256 into run.json. The list never reaches the runner.
- AC rows:
  - AC-1: with `--input X`, the runner on both sides receives X (or a stated per-input flag) and run.json records the same sha256. Planted failure that must fail: a run whose runner never opens X still reports X in run.json (today's behaviour), and the test detects it with a runner stub that logs its argv.
  - (Alternative under the same row, owner choice) the command refuses `--input` with a named error until forwarding exists. Planted failure that must fail: exit 0 with an unused input.
- Kept apart from DRAFT-EQUIV-COMPARE-REPORT: different action (run vs compare), artifact (runner argv vs comparison report) and acceptance (steer.md 11.7.97).
- Nearest MG: MG-907 and MG-954 (pass); new id.

## DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT: in fullsong study mode the CLI tool-use loop must send the brief's window text, not the fixed MG-060 trance text

Source: codex-wave-020:87, docs/lab/research-review-audit/agents-1210b/b87-study400-design-v4.md:274-292 (section 2.6: the shipped route's hard-coded "five-minute, seven-track progressive trance study in D minor at 128 BPM" text; study route item 2 "No reference notes or reference facts in any ... system text"), with E9 at line 970. Child of a record row (child_b=yes); no id allocated.

Verified gap (origin/main a83bbcbd9, `git show origin/main:tests/tools/real_validation.cpp`):
- :3002-3025 `windowSystemText(reference_, w)` always writes "an original five-minute, seven-track progressive trance study in D minor at 128 BPM" (:3012-3014), whatever the song.
- :3027-3080 MG-1133 study mode exists: `studyWindowSystemText(song, brief, w)` writes the brief's bars, track count, preset, key, tempo, meter and quotes the brief prompt; the API path uses it (:3112, :4217).
- :4618-4628 on `--backend cli` with the tool-use variant, the CLI tool-loop runner sets `req.system = windowSystemText(reference, w) + systemSuffix` (:4627) for every window, with no study check, so a study run (`--brief-file ...`, :4489-4527 builds `reference` from the brief) sends the fixed D-minor 128 BPM trance text instead of the brief's text. No refusal of `--backend cli` with a brief was found (:1985-2010 allows fullsong on cli).

AC rows (each fails on its own planted defect):
- AC-1: a mock CLI study run (`fullsong --backend cli --mock yes`, tool-use, brief in C major at 96 BPM, 4 tracks) records for every window a CLI-cell system text byte-equal to the API backend's first request for the same brief and window (`fullsongFirstRequest` with the study brief). Planted failure that must fail: today's :4627 override (text contains "progressive trance study in D minor at 128 BPM").
- AC-2: no system text of a study run on either backend (plan-only and tool-use) contains "D minor", "128 BPM", "seven-track" or "progressive trance" unless the brief itself states them. Planted failure that must fail: a study brief path that calls `windowSystemText` in any one window.
- AC-3: the reference (non-study) fullsong run keeps `windowSystemText` byte-identical on both backends (regression guard). Planted failure that must fail: routing a reference run through `studyWindowSystemText`.
- AC-4: the CLI study system text keeps the matched-sentence suffix (`kFullsongCheckShared`, and `kFullsongCheckToolsOnly` in T only) exactly as on the API backend. Planted failure that must fail: dropping or duplicating the suffix on the CLI path.

Nearest MG items: MG-1133 (pending, FS-B study inputs; acceptance "matched prompts are byte-identical to the aisong arm's for the same brief" on the mock adapter) is amendable: the defect is in its study window text on the CLI loop path, and its acceptance does not test the CLI backend. MG-1215..MG-1219 (pass, CLI backend) are recorded and test backend options, dry run, caps, resume and hash parity, not the window text; a change there would be a new id, not a reopen (cycle-time rule 8). Proposed route: `b proposed: amendment to MG-1133 (pending item); no id allocated (DRAFT-FULLSONG-CLI-STUDY-WINDOW-TEXT)`.
