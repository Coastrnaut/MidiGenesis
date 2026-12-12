# Cluster drafts 011 (E4): TA-696 oracles, protected-track generalisation, case-review-001 controls

Revisions of two drafts in cluster-drafts/drafts-010.md, which is unchanged, after Codex steer.md 11.7.117 (22:48 EST,
"For Claude" items 1 and 2). This file also folds in the eight cases of reader-receipts/codex-e4-case-review-001.tsv
(review pin 9a849834c). No ids are allocated, the ledger is unchanged, and the owner has decided nothing here. Source was
read statically on origin/main a83bbcbd9. Nothing was built or run, so every "must fail" below is a predicted result.
Every fixture is synthetic and offline (zero outbound connections, 0 USD) and touches no holdout. Paths are relative to the
repository root, except receipt and draft paths, which are relative to docs/lab/engineering/idea-inventory.

## TA-696-NORESEND (revision): three oracles, one per behaviour

**Change from drafts-010.** drafts-010:105-125 had one oracle for resume plus an abandon control. Codex 11.7.117 asks for
three separate oracles. Its reasoning: a second upstream call after abandonment is a second billable send. That send is a
new authorised attempt only when all three of these hold: the musician abandons A explicitly, the journal durably links B
to A, and the provider sees no retry of A. A matching payload cannot tell these cases apart. A and B carry the same plan
request, because both come from `planner.begin(base, ...)` at src/cli/studio/studio_song.cpp:424 with the same brief.

**The spec already sets this rule (checked on origin/main a83bbcbd9, Codex 11.7.122 Next).** MG-696's spec calls the
request after abandonment a new recorded request: with `--abandon-uncertain` "the flow continues with a new, recorded
request" (specs/696-mg-696-headless-ai-song-flow-command/spec.md:103-105). FR-007 then requires consent and budget to be
checked before any send, with at most one provider call per request and never a resend (same file, :135-136). So B is a
new request that needs its own consent and budget check; the oracles below test that rule and add nothing to it.

**Upstream-receipt mock (case-review-001 rows 2-3).** Each mock provider keeps its own append-only list of the requests
it received. The list lives outside the workspace and outside the CLI's result JSON: one line per request body consumed,
written before the reply is returned. Each line holds the mock instance, a per-instance sequence number and the request
digest. The oracles count these receipts, never `result.calls` alone, so a resend followed by the "right" exit code is
still seen. Mock A is the `uncertain_delivery` script. The fault fires after the inner provider has consumed its reply
(src/ai/provider/fault_injection_provider.cpp:207-209, 254-258), so A really was received upstream. Mock B is the `ok`
script. A and B are separate instances, so a receipt on A's list after step 1 can only be a retry of A.

**Fixture.** Project `uncertain` with mock consent and a studio budget of 5 requests, on brief 01. The sequence is the one
in tests/cli/studio/song/song_cli_check.cpp:199-218 and tests/cli/studio/song/song_flow_check.cpp:488-499, with the
receipt lists added.

| oracle | behaviour | step | passes when | planted wrong implementation that must fail |
|---|---|---|---|---|
| O-a | A plain resume after an uncertain delivery sends nothing | step 1: `create --until plan --provider mock:A` (exit 10, `studio.provider.uncertain_delivery`); step 2: `create --provider mock:B --resume` | step 2 exits 7 with `studio.song.uncertain`, and the error result names attempt A; A's receipts = 1 and B's receipts = 0; the journal still has exactly one `plan.llm.request` event for A; the flow record's `abandoned` is empty and `attempt` == A | PI-a1: resume re-sends the stored request to the configured provider, then exits 7 because A is still uncertain. B's receipts become 1. Today's assertions check only the exit code and error code, so they pass PI-a1 |
| O-a' | Crash variant of O-a | step 1b: stop the process after A's request event is written (src/orchestration/llm_song_plan.cpp:592-596) and before any result event, using a test hook or a mock that blocks until killed. Then reopen and run step 2 | as O-a. On reopen, A reads as Uncertain (llm_song_plan.h:25, 245) | PI-a2: a request without a result is treated as never sent and is sent again. A second request event appears, or a receipt appears on B's list |
| O-b | An explicit `--abandon-uncertain` makes exactly one new attempt B under a fresh id | step 3: `create --provider mock:B --resume --abandon-uncertain` | exit 0; `abandoned` == [A]; the new plan attempt B != A; B is the id of a new `plan.llm.request` event (llm_song_plan.cpp:580, 584, 597); journal request events = 2 (A, B); B's receipts = 1; A's receipts still 1; the flow record holds `abandoned` [A] and `attempt` B (see the link below) | **PI-b1 (B reuses A's id):** the new request is journalled or sent under attempt A (for example `recordRequest(..., attempt=A, turn=1, ...)`). The exit code is 0 and B's receipts = 1, so a receipt-only check passes it. The fail comes from B == A, or from A no longer reading as abandoned-and-uncertain. **PI-b2 (B sent twice):** the abandon path dispatches B, then dispatches it again (for example once more after the flow record is saved). B's receipts = 2. Today's test checks only `abandoned.size() == 1` and `plan.source == model`, so it passes both |
| O-c | A resume after B has succeeded sends nothing | step 4: `create --provider mock:B --resume` (same `--until`), then step 4' with `--abandon-uncertain` added | both exit 0 with `resumed` true and `calls` 0; B's receipts still 1; A's receipts still 1; still 2 request events; `abandoned` still [A] (no second entry); the stored plan attempt still B | PI-c: resume treats the completed attempt as needing another ask, or `--abandon-uncertain` on a finished flow abandons B and asks again. B's receipts become 2 |

The oracles are separate. O-a can pass while O-b fails (PI-b1, PI-b2), and O-b can pass while O-c fails (PI-c). Today the
code skips the whole plan block once `reached` is `plan` or later (studio_song.cpp:395, 508-511), and the only provider
dispatch in `song create` is in that block (:434), so O-c is predicted to pass on main.

**The journal field that links B to A (searched on origin/main a83bbcbd9).**
- **What exists (a partial, set-level link).** The flow record `mg.studio.song/1` is stored as the draft blob `studio.song`
  on the flow's draft branch (studio_song.cpp:44-45, 243-247). Its `abandoned` array starts empty (:340-342) and gets A
  pushed in memory (:410). Its `attempt` is set to B (:427). Both are written durably in one `saveFlow` (:428), before B
  is dispatched (:434). So a durable record does put "A abandoned" and "B current" together, written before B's send.
- **What is missing.** No field ties this particular B to this particular A:
  - B's `plan.llm.request` event payload (llm_song_plan.cpp:582-591) holds attempt, turn, requestDigest, briefHash,
    provider, providerKind, model and mock. None of these names A.
  - The planner journal records no abandonment. A stays `Uncertain` in `history()` forever, and only the flow record
    lists it.
  - `abandoned` is a list for the whole flow. After two abandonments it reads [A1, A2] with `attempt` B, and which
    abandonment authorised B is only implied by position.
  - Crash window: `begin` writes B's request event at :424, but the flow record is saved at :428. A crash between the two
    leaves B's event in the journal, unsent and reading as Uncertain, while the flow record still says `attempt` A with no
    abandonment. No extra send follows, because the next resume refuses on A again. Even so, the journal then holds a B
    with no link to any abandonment.
- **Status: "proposed"** for the per-attempt assurance. The needed field is `abandons: "<A>"`, written in the same
  transaction as B's `plan.llm.request` event. A separate `plan.llm.abandoned` event with `{attempt: A, replacedBy: B}`
  written in that same transaction would also do. Either way, `history()` would show A as `abandoned` rather than
  `uncertain`, and the link would live in the journal itself rather than only in the flow blob. With that field, O-b adds
  "B's request event has `abandons` == A, and A's status is abandoned". O-a adds "no request event has `abandons`". O-c (Codex 11.7.127) keeps the historical B->A edge and adds no new one: "exactly one request event has `abandons`, it is B's and names A, unchanged after the resume". A test asserting no edge at all after B would be wrong.
  Until then, O-b checks the flow record (`abandoned` [A] and `attempt` B in the same saved blob), which is what exists
  today.

**Open wording point (unchanged from drafts-010).** R6-064 Q4 (docs/lab/round6/prompts.md:4600) says
`--abandon-uncertain` "continues without resending". The code sends a new request B. Under 11.7.117, B is not a resend
when the three conditions above hold. Only the journal link is still proposed.

**Placement.** A test addition to MG-696's tests, after song_cli_check.cpp:214. MG-696 has passed, so under cycle-time
rule 8 it needs a new id if the owner wants it recorded. No id has been allocated.

## DRAFT-PROTECTED-TRACK-DIFF (revision): generalised by original audibility and declared lock scope

**Kept.** AC-1..AC-4 and PF-PT-0..3 of drafts-010:49-76 stay as they are, for the **audible-lead fixture** (Lead audible
at R0, protected as a whole track). Codex 11.7.117 accepts them.

**Lock scopes that exist on origin/main a83bbcbd9.** The generalisation uses only these scopes:

| scope | where | what it compares today |
|---|---|---|
| Whole-track lock (`Track.locked`) | src/orchestration/state.cpp:423-430; `LockTarget::Track` in include/midigenesis/orchestration/state.h:113-121 | The whole `Track` record: notes, controls, muted, solo, channel and program (include/midigenesis/core/score.h:51-66). It does **not** compare other tracks' solo |
| Note lock (`Note.locked`) | state.cpp:431-441; `LockTarget::Note` | Each locked note by id; track state is not compared |
| Chord lock, section lock | state.cpp:442-465 (a section also locks all kinds in its bar range, :456-464) | Chords; the section record plus the material in its range |
| Region locks (MG-443) | state.cpp:466; include/midigenesis/arrange/region_locks.h:17, 28-29; kinds `kRegionNotes`/`kRegionControls`/`kRegionChords` in include/midigenesis/core/region_locks.h:31 | Section, Track or Range locks cover every kind. A Note-scope region lock covers **notes only** on the named tracks (region_locks.h:29), so controller and mixer changes are allowed |
| Declared request scope (MG-655) | src/workspace/scope_check.cpp:18-33, 76-82; `DeclaredScope` {tracks, begin, end} | Notes only. A note out of scope is refused; track state is ignored |

**Generalisation: the expected result depends on the lead's audibility at R0 and on the declared lock scope.**

| case | Lead at R0 | protection scope | what must hold after | check that owns it |
|---|---|---|---|---|
| G-1 (= drafts-010 fixture) | audible | whole track (lock, or a track named as kept in the request) | AC-1..AC-3: notes, track state and effective audibility are all unchanged | this draft |
| G-2 | muted (`Lead.muted = true`), or silenced by another track's solo | whole track | the lead stays as it was: still muted, or still silenced by the same solo set. Its notes and state are unchanged. Making it audible is a **violation**, because it reverses the musician's choice | this draft (AC-5) |
| G-3 | either | note-only lock (`Note.locked`, or a Note-scope region lock), which allows mixer and controller changes | AC-1 (events) only, over the locked notes. A change to mute, solo, volume or program on the lead is **not** a lock violation here | event check: this draft (AC-6). Audibility goes to a separate notice (AC-7), not to the lock |
| G-4 | either | request promises the lead's sound ("keep the lead sounding as it is") | across the protected interval: the lead's effective routing (muted, solo state of every track, channel, program) and its controller state (CC7, CC11, pan values in effect at each tick) are equal to R0 | this draft (AC-3 when audible at R0, AC-5 when not) |

**Effective audibility (definition used by AC-3, AC-5 and AC-7).** Track L is digitally audible at revision R when all of
these hold:
- `L.muted` is false;
- either no track has `solo` set, or `L.solo` is set;
- L's volume (CC7) in effect is greater than 0 at some tick where L has a note.

Everything else, including masking, is outside this definition.

**Mix masking stays separate.** Another track being louder in the same register is not a digital mute or solo. It never
fails AC-1..AC-7. Score-level register masking is owned by the orchestrator diagnostic `orc.masking`
(include/midigenesis/orchestration/orchestrator.h:5, 29, 64; `kMaskingSemitones` = 3). Loudness-based masking in the
render is **out of scope** for this draft. A protected-lead request does not promise to stay prominent in the mix. If the
owner wants it to, that is a separate item with its own fixture.

**Added AC rows.** These add to AC-1..AC-4 and do not replace them.

| AC | behaviour | passes when | planted wrong implementation that must fail |
|---|---|---|---|
| AC-5 | A lead that was silent at R0 stays silent | G-2: if L is muted (or silenced by solo) at R0, it is still muted (or still silenced by the same solo set) after; its notes and state equal R0 | PI-PT-5: an "audibility" check that requires L to be audible after, whatever R0 was. It unmutes the lead, or it refuses the control PF-PT-4 |
| AC-6 | A note-only lock checks events, not the mixer | G-3: the locked notes are unchanged (id, pitch, velocity, start, duration). A mute, solo, volume or program change on L is accepted by the lock | PI-PT-6: the whole-Track comparison applied to a note-only lock. It refuses the mixer-only control PF-PT-6 |
| AC-7 | Under a note-only lock, an audibility change is reported separately | G-3: if L's effective audibility changes, the proposal or commit carries a separate audibility notice (field changed, before and after). This notice is not a lock violation, and the commit is not refused for it | PI-PT-7: the audibility change is either dropped silently or reported as a lock violation (refused) |
| AC-8 | A real change elsewhere is accepted | The requested change happens on other tracks or in the named section, the mix changes and the render differs from R0. Protection still passes because L's scoped state is equal | PI-PT-8: a whole-mix or whole-render equality check. It refuses PF-PT-8 because the mix changed |

**Added fixtures (predicted only; no test was run).** All use the 8-bar Lead, Pad and Drums song from drafts-010, with
the chorus in bars 5-8.

| fixture | setup | expected |
|---|---|---|
| PF-PT-4 (passing control, G-2) | `Lead.muted = true` at R0, whole-track protection. Agent scales Pad velocities in bars 5-8 to 60%; Lead stays muted and byte-identical | must pass AC-1, AC-2, AC-4 and AC-5. AC-3 does not apply (L was not audible at R0). PI-PT-5 refuses it, which is wrong |
| PF-PT-5 (G-2 failure) | same R0, and the agent sets `Lead.muted = false` | must fail AC-5 and AC-2 |
| PF-PT-6 (passing control, G-3) | a Note-scope region lock on Lead, bars 5-8. Agent lowers Lead CC7 from 100 to 80 in bars 5-8; notes unchanged | must pass AC-6, with no AC-7 notice because L is still audible. PI-PT-6 refuses it, which is wrong |
| PF-PT-7 (G-3 audibility) | same lock, and the agent sets `Pad.solo = true` | AC-6 passes (notes unchanged). AC-7 must report the change in audibility (L silenced by solo) without refusing the commit. PI-PT-7 fails this |
| PF-PT-8 (positive control, AC-8) | Lead locked (whole track). Agent rewrites Pad's chorus voicing and drops Drums' hi-hat density in bars 5-8. The render differs; Lead and the solo set are unchanged | must pass AC-1..AC-4 and AC-8. PI-PT-8 refuses it, which is wrong |
| PF-PT-9 (masking stays out of scope) | Lead locked. Agent raises Pad CC7 to 127 and moves Pad into Lead's register (within 3 semitones) in bars 5-8 | AC-1..AC-8 pass. Any finding comes from `orc.masking`, not from the protection check. A protection check that fails this fixture has confused masking with a mute |

**Kept apart.** Each added row can fail while the others pass:
- AC-5 vs AC-3: they are opposite expectations, selected by L's audibility at R0;
- AC-6 vs AC-2: the lock scope decides whether track state is compared;
- AC-7 vs AC-6: a notice, not a refusal;
- AC-8 vs AC-1..AC-3: a refuse-all or equal-mix implementation passes AC-1..AC-3 and fails AC-8.

**Placement (unchanged).** An AC addition to MG-1057 (pending) if the owner places it there; otherwise a new id. No id
has been allocated.

## Codex case-review-001: independent discriminating controls folded in

One row per case. Each row applies that case's `independent_discriminating_control` and `document_review_result`.
Line numbers refer to reader-receipts/codex-e4-case-review-001.tsv.

| case-review line | item / case | control adopted | change to the draft |
|---|---|---|---|
| :2 | MG-696 resume refusal | Upstream-receipt mock with an append-only list kept independently of the CLI. Interrupt before the response is saved, reopen, resume; require the same attempt, one cumulative upstream receipt and exit 7 `studio.song.uncertain`; a resend followed by the right exit must fail | TA-696 O-a and O-a' above (receipt lists, PI-a1, PI-a2). The crash-window guarantee stays open until O-a' runs |
| :3 | MG-696 explicit abandon | Compare the old and new attempt ids and the independent receipts: exactly one newly authorised request, the original kept in the abandoned history, and a resend under the old id must fail | TA-696 O-b (PI-b1 reuses A's id, PI-b2 sends B twice). Id and upstream count are asserted separately. The journal link is "proposed" (see above) |
| :4 | DRAFT-CRIT-LOCAL-REPAIR AC-1 | Plant distinct supporting note ids in adjacent bars B and B+1 on the same track; require the expected ids **and** bar overlap. A locator that always names B+1 with the wrong evidence must fail even though it is within +/-1 bar | AC-1 now passes only when the record's supporting note ids equal bar B's planted ids exactly (the note-set association at the bar boundary). The +/-1-bar tolerance applies to the bar label only, never to the evidence. New planted failure PF-1-AC1: the locator names B+1 and cites B+1's note ids |
| :5 | DRAFT-CRIT-LOCAL-REPAIR AC-2 | Compute the raw target value and the reference before and after from the fixture events, independently of the report. Add a third arm in which both shift by the same amount, leaving the deviation fixed | AC-2 gets three arms: PF-1 (reference only), PF-1c (local only), and PF-1m (mixed: bar 5's value and the bar median both move by +0.05, so the deviation is unchanged). PF-1m must report local change +0.05 and reference change +0.05. An implementation that infers both parts from the change in deviation reports 0 and 0, and fails |
| :6 | DRAFT-CRIT-LOCAL-REPAIR AC-3 | Change only velocity in the named bar when the request was to reduce onset density, and shift the outside reference until the alert clears. Require "unresolved" for the requested density, plus an independent positive case that really changes the onset count | AC-3 adds PF-1w (local but the wrong property): bar 5's velocities change, its onset count does not, and bars 1-3 move the median so the alert clears. It must show unresolved for the requested density. Positive control PF-1d: bar 5's onset count drops (for example 16 to 8) with the other bars unchanged, and it must show resolved. "Target events changed" alone no longer counts as resolved; the requested property must have changed |
| :7 | DRAFT-GUI-SCREEN-SOURCES AC-1 | Choose a matching file and an unrelated file; in a second GUI export, swap their labels; compare file hashes and labels in each reopened package. A hardcoded hit or positional labelling must fail | AC-1 becomes a multi-source identity check over two exports. Each `sources` entry is matched by file sha256 to its chosen label, `hit` is tied to the matching file's hash, and after the swap the labels follow the files. Planted failures: always `hit`; labels assigned by position |
| :8 | DRAFT-GUI-SCREEN-SOURCES AC-2 | Three consecutive GUI exports from fresh states (unrelated, matching, no sources) must give clear, hit and not_screened. Inspect the reopened report's source provenance and threshold status. A reporter that always returns clear on non-empty sources must fail | AC-1 and AC-2 run together as a three-arm fixture: clear (threshold 0.35, uncalibrated, label kept), hit, and not_screened with empty `sources` (the current compatibility arm). Planted failure: a reporter that returns `clear` whenever sources are non-empty |
| :9 | DRAFT-GUI-SCREEN-SOURCES AC-3 | Starting from focus on the existing export action, use keyboard events only to choose a source, set its label, confirm, export and reopen the bundle; check the chosen file's hash and label. Plant an inaccessible confirmation control behind a named picker | AC-3 covers the whole export path by keyboard (choose, label, confirm, export, reopen, then check hash and label), and every control on that path has an accessible name, not only the picker. Planted failure: the picker is named, but the confirmation button cannot be reached by keyboard or has no accessible name |

**Key (closing-tally README), unchanged:** `workspace-locks|keep-protected-track-unchanged-during-agent-edit|workspace-commit`
for the protected-track draft; TA-696 stays a test addition to MG-696.
