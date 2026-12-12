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
