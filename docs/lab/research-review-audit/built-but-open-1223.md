# Items whose engineering work looks built, 23 December 2026

**Answer.** R128 left 35 research items that have an open engineering id with code. Of these 35:

- **1 can be closed:** RP-681. Its acceptance only asks that the checks are run and recorded; one of the four fails.
- **5 lack one part:** RP-548, RP-665, RP-718 (each has an id), RP-399 and RP-733 (part of the gap has no id).
- **29 stay open.** A part of each is built, but two or more parts are not, or the part that decides the item is not.

Built code does not close an item: these items name 138 open ids, and none of them is recorded as passed in the ledger of today.
19 engineering ids look complete and only need to be recorded (list below).

Build: `336579c95f`, the build of gate 1 (4,756 of 4,764 tests passed, 8 skipped). "Run" means that I ran the program on a
planted case; "gate" means that a named test passed in that gate. All providers were mocks; nothing was sent.

## Can be closed

**RP-681.** Closing text: "Four checks ran on build 336579c95f. (1) The disclosure names notes and track names: **fails**.
The settings text speaks of a summary, note count and pitch range, but a role reads exact notes, also of another track
(MG-3991, MG-3993). (2) Without consent nothing is sent: passes (run: exit 8, 0 calls; gate `core.online_offer_consent_declined`).
(3) An empty answer at the length limit, a transport failure and an unreadable answer give three records: passes (run:
`reply_cut` with 0 bytes, `timeout`, `malformed_reply`; gate `core.role_fallback_outcomes`). (4) Partial work at the limit
is kept and labelled: **passes in part**. A cut plan is labelled and continued (gate `core.plan_continuation`), the AI panel
keeps an unusable reply (gate `test_verb_reply_kept`), but `provider send` shows the cut text once and does not keep it."
*Limit:* reason 1 of REV-08 does not hold on this build; closing the item must not be read as a pass. The settings text was
read in the source, not seen in the window.

## One part missing

| Item | Met | Missing |
|---|---|---|
| RP-548 score export | Run, two planted songs, by `export` and `studio export`: later tempi and keys, chords of unequal length, drums, dynamics and ties are written, all bars are full, the losses are listed, and the structure check ran | **Church modes: D dorian is written as D major (two sharps), and the report has no line for the score.** Seen for all 5 church modes and 3 presets (funk, modal jazz, jig). MG-4216, not built; the item does not name it yet |
| RP-665 replay | Overlapping notes of one pitch come back whole (gate `mgl.r6_decompile_overlap_lossless`); replay and the list of differences per track (gate) | A stored MIDI hash still has no writer version in the chart check and the factory record (run): MG-3967. The planted difference is another seed, not a changed engine |
| RP-718 build defects | Include cycle, long paths and nesting depth have tests that pass (MG-2141 is only not recorded) | A bundle over the size limit is refused, not split: MG-2101 |
| RP-399 differences | Run, 17 kinds of change on 28 songs: **all right now, 12 before**. A merge now takes a changed chord, energy, setting and release velocity (4 songs) | Locked first and last songs: MG-3881. Order by likeness was never run. A search for a melody over a bass has no command and **no id** |
| RP-733 brief to plan | Run with `generate --prompt`: "C sharp minor", "1/16 hats", "7/8 with 1/8 notes" and 0/4 are right; defaults are marked; "two minutes", "two-minute", "three minutes" and "ninety seconds" in words give that length (6 phrases); lengths that are not read ("2-minute", "2:30") are named as ignored; two keys or two tempi give a conflict line | **The preview (`--read-back`) shows another length than the song gets** for a length in words: for pop 112 bars against 56, "unresolved: none" (6 of 6 phrases): MG-4299. **Two metres ("3/4 or 4/4", "7/8 then 4/4"): the first is used and no line says so,** in both commands (5 of 5 phrases): **no id** |

MG-1402 (edit the reading in the window) is also open on RP-733, but the acceptance does not ask for it.

## Stay open

| Item | Built (how checked) | Not built or not met |
|---|---|---|
| RP-223, 234, 464 documents | Some check code | The moves themselves; MG-1183, 1195, 1114 have no code; MG-1099 and 1113 have open tasks |
| RP-321 theory checks | Crossed parts, repeated leading tone and vi7 are right now (run, 92 rows) | Still wrong in each of 3 keys: 3 metric cases (MV10, 11, 13), leading tone LT01, 3 counterpoint cases (no id found); trumpet MG-4192; six checks have no command |
| RP-361 metric cards | 153 cards print (run) | 148 say "unchecked"; none names a gaming test: MG-4010, 3976 |
| RP-377, 378, 753 listening | Packet code | Replays, omitted rows and weak excerpts: MG-4407, 3979, 3980 |
| RP-420, 422, 429 run driver | Refusal by stop reason (gate) | Most driver ids, bundle parts MG-2101, paired verdicts MG-2091 |
| RP-460 edit the plan | Key and section texts (run: "E", "F#m" right, "H sharp-ish" and empty refused, nothing saved) | Edits saved in the window, fields without effect, a typed tempo: MG-3985, 3987, 3988 |
| RP-512 revision loop | Part of the loop (gate) | It does not remember solved findings: MG-3957, 2643, 2715 |
| RP-522 what exports drop | Tempo, keys and dynamics | Rests printed with a wrong length: 71 of 730 in one song, 585 of 836 in modal jazz, 3 of 1,564 in funk, none in a plain pop song; no triplets; MIDI losses not listed (run): MG-4003, 4004, 4005 |
| RP-523, 623 outside readers | Dynamics and controller round trip (gate) | No notation program or DAW has read a file: MG-1229, 1916; a bar that is too short is not found: MG-2113 |
| RP-525 network capture | Address check, canary test code | Capture by the operating system: MG-1343, 1367 |
| RP-526 less content sent | Send rights on every route (gate) | Private marks MG-4303, 3992; choice in the window MG-1227; quality cost not measured |
| RP-527, 551, 594 call records | Sampling values, unverified names (gate) | Probes MG-1361, 1366; served model kept apart and call time MG-3995; hardware and cache MG-2237 |
| RP-529, 635, 654 limits | Whole run checked before the first send (gate) | Reserved against spent MG-1374, 1375; times per stage MG-1779; every recorded call MG-3515; several machines |
| RP-593 cut replies | A cut reply has its own code and exit (run) | AI panel MG-3996; rate per model; offer of a section |
| RP-597 no silent repeat | Export is atomic; repeats of Claude Code are recorded (gate) | One list of repeats MG-3990; retry records MG-2449, 2450, 1627 |
| RP-613 albums | A copied song is flagged (run) | A drums-only song is called "clear" with 0 passages compared (run, 2 albums, all 9 pairs): MG-4006; no signature in `album check` (run): MG-4011 |
| RP-620 diagnoses | Findings give bar and notes; another chord changes the answer (run) | Findings for a bar name no track (run, 151 findings in 3 songs); one refusal form everywhere MG-3492; quotes checked MG-3889 |
| RP-670 rhythm | 30 ms delay on lead downbeats (gate) | Swing is the same at 80 and 160 bpm (run, jazz and modal jazz, 2 seeds each): MG-2290; 240 bpm is refused, so that case cannot run; MG-2041, 2078 |

## Engineering ids that look complete but are not recorded

Every acceptance point has a named test that passed in gate 1:

- **Requests and plans:** MG-3948, 3952, 3986 (also run). **Theory:** MG-4190, 4191 (also run).
- **Edits:** MG-4160, 4161 (4161 also run; it waits in the ledger for MG-3955). **Rhythm:** MG-3496.
- **Export:** MG-3917, 3918, 3920 (3920 also run) and their parent **MG-2119**, whose note says "nothing is built", although
  the tests of all its five points pass.
- **Runs and safety:** MG-1228, 1352, 1354, 1506, 2141, 2648, 4036.

I matched names and test lines; I did not review the code. Task lists of MG-3948, 3952, 3986, 4036, 4190, 4191, 1354 and 2119
still show open tasks. The records are engineering's to make.

**The ledger says "not on main yet", but the code is there and its tests passed:** MG-3939 (no open task), MG-4207 (9) and
MG-4369 (10). With MG-4207 built, the privacy guide's sentence that call records are "not switched on yet" is out of date (MG-3990).

**Not complete although code exists:** MG-1227 (no choice in the window), MG-2871 (3 of 7 points tested, no program calls it),
MG-2379 (one point moved to MG-3888), MG-1153 (planted calls only), MG-1235 and MG-1254 (tests pass, no command offers them), MG-1392 (owner step).

## Limits

- One build, Windows. Window parts were judged from tests and source. I did not start the studio.
- Correction, 20:42 EST: the first version said that "two minutes" is ignored and 240 s come out. That was wrong. I had read
  only the preview and had not made the song. The rows of RP-321, 522, 548, 613, 620, 670 and 733 were then run with more cases.
- Still resting on one case each: RP-665 (one chart check, one factory record), RP-593 and RP-681 (one reply of each kind,
  one role reading one other track), and the refused key texts of RP-460.
- For the open items I checked the part that decides; ids without any code line were not searched for under another name.
- Work files: `C:/GIT/MidiGenesis-tmp/research-r/R134/`. No ledger was changed.
