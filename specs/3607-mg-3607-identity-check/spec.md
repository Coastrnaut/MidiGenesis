# MG-3607 · Prove a manual chart edit keeps its parent's identity

Tool request from the Music session, which owns the funk titles. Owner decision 108 (contract A) and rule 8C apply:
an explicitly supplied edit of any existing part may change the pitch of lead notes away from the hook anchors, and
no onset may move. Every changed phrase needs its own identity proof; a section-wide average never replaces one.
Owner decisions 111 and 112 (2026-12-16, relayed by the lead) extend it: every hook occurrence and every answer keeps
its exact interval sequence and doublings; lead notes outside hook phrases may change pitch with attacks, onsets and
releases kept; backing notes may move a half step in key and harmony; missing chord or key data blocks. Owner decision
114 lets onsets outside hook and answer phrases move by at most 15 ms under the rules of FR-16. Owner decision 127 adds
backing-riff checks (FR-17).

## User scenarios

1. Music edits the lead of a funk chart by hand and runs
   `midigenesis chart check --identity PARENT CANDIDATE --anchors ANCHORS.json`. When only authorised pitches inside
   declared phrases changed and every anchor is intact, the verdict is `pass` (exit 0) with one proof per lane and per
   phrase.
2. The edit touched an anchor, moved an onset or release, or added, deleted, split, merged or moved an attack to
   another lane. The verdict is `fail` (exit 5) and names the first changed protected event: check, lane, absolute
   tick, the event before and after.
3. The anchors file asks for a check the tool does not know, or an anchor names an event the parent does not have.
   The verdict is `unknown` (exit 7): the candidate is blocked, never passed.
4. Two returns of the hook are declared as linked phrases. Each keeps its own proof; the group passes only when every
   member passes, so one local failure leaves the whole linked proposal unselected.
5. An agent asks the same question through the MCP tool `chart.identity_check` with the two chart texts and the
   anchors object, and gets the same JSON object.

## The anchors file (`mg.chart.identity-anchors/1`)

```json
{
  "schema": "mg.chart.identity-anchors/1",
  "dialect": "funk",
  "required": ["attacks", "timing", "anchors", "outside", "controls", "conductor", "harmony"],
  "lead": "LEAD",
  "backing_repitch": true,
  "onset_nudge": true,
  "riffs": [{"id": "pocket", "lane": "BASS", "occurrences": [{"start": 0, "end": 3840}, {"start": 3840, "end": 7680}]}],
  "harmony": {"scale": [9, 11, 1, 2, 4, 6, 7],
              "chords": [{"name": "A7", "start": 0, "end": 7680, "tones": [9, 1, 4, 7]}]},
  "phrases": [
    {"id": "hook-1", "lane": "LEAD", "start": 0, "end": 7680, "fields": ["pitch"], "link": "hook", "role": "hook",
     "anchors": [
       {"kind": "motif_head", "tick": 0},
       {"kind": "entry", "tick": 0},
       {"kind": "exit", "tick": 7200},
       {"kind": "unison", "tick": 1920, "with_lane": "HORN"},
       {"kind": "kick_bass", "lane": "BASS", "tick": 0, "with_lane": "KICK"},
       {"kind": "handoff", "tick": 7200, "with_lane": "GTR", "with_tick": 7680}
     ]}
  ]
}
```

- `schema` must be the value above. `dialect` (`funk` or `industrial`) is needed when an input is chart text and no
  `--dialect` is given; when both are given they must agree.
- `required` lists the checks that decide the verdict. Absent: all seven known checks. A name that is not one of the
  seven is reported as a check with status `unknown`.
- `role` (`hook` or `answer`) marks a hook occurrence or an answer to the hook (decision 112).
- `lead`, `backing_repitch` and `harmony` (decision 111): `harmony.scale` lists the key's pitch classes (C = 0) and
  `harmony.chords` the chords as half-open tick spans with their chord tones. `backing_repitch` needs `lead`.
- A phrase is a half-open tick span `[start, end)` of one lane. `id` is unique. `fields` lists what may differ on
  non-anchor attacks inside the span: `pitch`, `velocity` (default `["pitch"]`). `link` names a group of returns.
- A lane is named by its exact MIDI track name or by the dialect's lane code (for example `LEAD` maps to its track).
- Anchor kinds: `motif_head`, `entry`, `exit` (one lane), `unison`, `kick_bass`, `handoff` (two events: the second at
  `with_lane`, `with_tick`, default the same tick). `lane` defaults to the phrase lane. An optional `pitch` picks one
  attack of a chord; without it every attack of the lane at that tick is protected. `entry` and `exit` must be the
  first and last attack onset of the phrase in the parent.
- Unknown keys, a malformed value or a duplicate phrase id are a parse error (exit 4) and nothing is judged.

## Requirements

**Owner decision 128 (replaces decisions 111, 112, 114, 123, 124 and 127 as blocking rules).** Hook and lead
re-pitching, wide register moves and timing or note-length changes are allowed. Only two checks decide the verdict:
`attacks` (event identity: no attack added, deleted, split, merged, substituted or moved to another lane; when a lane
keeps its attack count and no added attack doubles a kept one, its attacks pair in onset order) and `denominators`
(the scored metric set: the same known metric ids and the same metric count on both sides, measured by the core
metric catalogue on the opened songs; lost and gained ids are reported, `metric_set_changed` on failure, `unknown`
when either side cannot be measured). The default `required` list is these two. Every other check below (timing,
anchors and the hook, quote and doubling rules, outside, controls, conductor, harmony and riffs) is still computed
and reported per lane and phrase, with its first finding under `report_only`, and never decides the verdict, even
when named in `required`. An unknown check name in `required` still gives `unknown`. Rules version
`mgchart-identity/2`. Where a requirement below says "fails", read "reports a failure" for every non-blocking check.

- FR-1. Read two inputs: Standard MIDI files (`.mid`, `.midi`) or MG Chart text, which is expanded and written with the
  builder's rules so that the exported MIDI is compared. Notes are read from a decoder that shares no code with the
  writer. Read only: nothing is written, no provider and no network.
- FR-2. Pair lanes by track name. Per lane, compare the attacks one to one by (onset, release): the multisets must be
  equal (`timing`) and the counts equal (`attacks`). Within one (onset, release) slot equal pitches pair first, then
  the rest in rising pitch order. Channel is always protected.
- FR-3. Classify the first difference of a lane: `onset_shift`, `release_shift`, `attack_added`, `attack_deleted`,
  `attack_split`, `attack_merged`, `lane_reassigned` (the removed attack appears in another lane), else `substitution`.
- FR-4. An attack outside every phrase of its lane must be identical (`outside`). Per lane the canonical listing of
  those attacks is hashed on both sides and the hashes must be equal. An attack inside one or more phrases may change
  only the fields every covering phrase allows (the intersection), and never if any covering phrase protects it with an
  anchor (the union of protections). Changing a non-authorised field fails `outside` with kind
  `field_not_authorised`.
- FR-5. Anchors (`anchors`): each protected attack keeps pitch and velocity; two-event anchors also keep their relation
  (unison and kick_bass: the interval of the two pitches and the shared onset; handoff: the gap from the first event's
  release to the second event's onset). An anchor whose event the parent lacks, an unknown kind, or an entry or exit
  that is not the phrase's first or last onset is `unknown`.
- FR-6. Non-note events of every lane (controllers, bends, programs, pressure) must be the same ordered list
  (`controls`); the conductor track (tempo, metre, key, markers) must be identical (`conductor`).
- FR-7. Report per lane and per phrase: attack counts of both sides, the status of each check, pitch and velocity
  changes, the phrase's own parent and candidate hashes, and the overlapping phrases whose protections it inherits.
  Linked phrases form a group whose status is the worst member status, with `same_edit` (whether every member changed
  the same pitches by the same amounts) as information only.
- FR-8. Verdict: `fail` when any required check fails, else `unknown` when any required check is unknown, else `pass`.
  `first_failure` names check, lane, phrase (if any), absolute tick, kind, before and after. Exit codes: 0 pass,
  5 fail, 7 unknown, 2 usage, 3 unreadable input, 4 malformed input or chart that does not compile.
- FR-9. Output: one JSON object `mg.chart.identity/1` (rules `mgchart-identity/1`) with `--json`, otherwise a short
  text summary that the object also carries as `text`. The same inputs give the same bytes; file paths are not in the
  object, only SHA-256 hashes of the inputs and the anchors.
- FR-10. The MCP tool `chart.identity_check` (read only, `mgl.read`) takes `parent` and `candidate` chart texts,
  `dialect` and the `anchors` object and returns the same object as the CLI for the same chart texts. MIDI inputs are
  CLI only: MCP tools read no files.
- FR-11. The logic lives in the Qt-free core; the CLI and MCP only read inputs and print.
- FR-12 (decision 112). In every phrase with a `role`, the parent's attacks of the phrase lane in onset order (then
  pitch) give the interval sequence; every consecutive interval, leaps included, must be the same in the candidate.
  Every doubling (a note of another non-drum lane any number of octaves or unison away whose onset is within 12 ticks of a phrase note, the
  builders' looseness being at most 3 ticks per lane) must keep its interval. Occurrences are numbered per role from 1
  in file order. A failure (check `anchors`, kind `hook.interval_changed` or `hook.doubling_changed`) names the
  occurrence (`hook 2`, `answer 1`), the interval index, the tick, the expected and the actual interval.
- FR-13 (decision 112). Lead notes outside the role phrases may change pitch where a phrase authorises it; attacks,
  onsets and releases stay identical (FR-2 to FR-4).
- FR-14 (decision 111). With `backing_repitch`, a note of a lane other than the lead (drum channel 10 excluded) whose
  only change is pitch is judged by the check `harmony`: it passes only when it moves at most one semitone, its new
  pitch class is in `harmony.scale` and it is a tone of the chord whose span holds the note's onset. Otherwise it fails
  as `repitch_too_far`, `repitch_out_of_key` or `repitch_against_chord`, naming lane, tick, before, after and the
  chord. Every other identity check still applies to it.
- FR-16 (decision 114). With `onset_nudge`, a parent attack whose slot has no partner pairs with a candidate attack of
  the same pitch and channel at most one beat away (nearest first); it is the same attack. The pair passes only when
  all hold, checked in this order, else check `timing` fails with that rule, naming lane, tick, the shift in ms
  (`shift_ms`, through the tempo map, rounded to 0.001) and the rule: the note is not in a hook or answer phrase
  (`onset_shift_in_hook`: those keep zero shift); |shift| <= 15.0 ms (`onset_shift_too_far`); the release is unchanged
  or moves by the same amount (`release_shift`); the beat slot is the same (`beat_slot_crossed`; the beat slot of a
  tick is its nearest-beat bucket, a beat being one quarter note: floor((tick + ppq/2) / ppq), defined here, not taken
  from the chart scorer); no section marker lies between the old and the new onset (`section_boundary_crossed`); no new
  overlap with a locked note of the lane, that is an anchor attack or an attack of a hook or answer phrase
  (`overlap_with_locked`); the order of attacks within the lane is kept (`order_changed`). An anchor attack never
  moves: its anchor fails. Without `onset_nudge` every onset shift fails as before.
- FR-18 (lead, 12-16, song 063). The hook rule covers hook occurrences, answers, quotes and doublings in any lane,
  layers included. A phrase may carry `role` `quote` (judged like a hook: exact intervals and doublings) or `doubling`
  with `doubles` naming the lane it doubles. A doubling phrase keeps its exact intervals and, note by note, its octave
  relation to the nearest same-pitch-class note of the doubled lane (within 12 ticks); a change is
  `hook.doubling_changed` naming lane, tick, expected and actual interval. A doubling note with no partner in the
  doubled lane, or an unresolved doubled lane, is `unknown`.
- FR-17 (decision 127). With `backing_repitch`, the anchors file must list the backing riffs (`riffs`: id, lane and
  the tick spans of every occurrence); without it `harmony` is `unknown`. A riff note may move only when, besides
  FR-14: (b) every interval of the occurrence keeps its direction (up, down or repeat; `riff_contour_flipped`); (c)
  every occurrence carries the identical change at the same position with the same delta
  (`riff_repeat_inconsistent`, naming the occurrence that carries the change); (d) rhythm and octave are unchanged
  (onsets and durations by FR-2 to FR-4; a move by whole octaves is `riff_octave_changed`). Failures (check
  `harmony`) name the riff, the occurrence (from 1), the tick and the rule. Occurrences with different attack counts
  in the parent, or an unresolved riff lane, make the riff `unknown`.
- FR-15 (decision 111). Missing chord or key data blocks: with `backing_repitch` but no `harmony` or an unresolved
  lead, or a re-pitched note that no chord span covers, `harmony` is `unknown`, never `pass`.

## Success criteria (synthetic fixtures under tests/fixtures/chart/identity/)

- SC-1. (a) A pitch-only lead edit away from the anchors, inside a declared phrase, passes.
- SC-2. (b) Changing an anchor's pitch fails and names that anchor's lane and tick with before and after pitch.
- SC-3. (c) Each of: onset shift, release shift, attack added, deleted, split, merged, and lane reassignment fails with
  the matching kind.
- SC-4. (d) Two linked returns where only one breaks: each phrase has its own proof and status and the group fails.
- SC-5. (e) A pitch change outside every phrase fails `outside`, and the outside hashes are equal for the passing case.
- SC-7. A hook occurrence whose leap is changed fails with its occurrence, index, tick, expected and actual interval;
  a changed octave doubling fails the same way; an untouched hook passes.
- SC-8. A backing half step to a chord tone in key passes; a whole step, an out-of-key and an against-the-chord
  re-pitch fail naming the chord; missing harmony or no covering chord gives `unknown`.
- SC-10. With `onset_nudge`: a 15.0 ms backing nudge passes; the same tick shift at a tempo where it is 15.1 ms fails;
  a nudge inside a hook phrase fails; a nudge across a beat slot fails; a nudge that newly overlaps a locked note fails.
- SC-11. Riffs: the same half step in every repeat passes; changing only one repeat fails; a direction flip fails; an
  octave change fails; backing_repitch without riffs is `unknown`.
- SC-12. Transposing a doubling layer by an octave or more fails `hook.doubling_changed`; the same layer moved with
  the lane it doubles passes.
- SC-13 (decision 128). Every report-only failure above keeps the verdict `pass` (exit 0) while its finding is
  reported; attack identity failures and a changed metric set give `fail` (exit 5).
- SC-9. Checked locally (not committed): Music's pilot 129 candidate (steps/s5) fails on the hook.
- SC-6. An unknown required check and an unresolved anchor give `unknown`, never `pass`. Two runs give identical bytes;
  the MCP tool equals the core object.

## Assumptions

- Music's private 103 and 129 fixtures are not committed; they may be run later from MidiGenesis-tmp.
- No studio row is added: the studio `chart check` output contract (MG-3593) stays unchanged, and the top-level CLI
  plus MCP cover the request.

## Notes: cross-check with research's hook guard (2026-12-16, local only, read-only)

Run once with a copied-out binary against research's independent guard
(MidiGenesis-tmp/research-r/hookguard, calib.json and planted.tsv). The hook phrases came from the guard's own
statement finder on O, with role `hook`. The verdict below is the hook report (report-only under decision 128, never
blocking). Private inputs are not committed.

- Stored steps: 95 rows. 32 were skipped (O unreadable here, or no template), 63 compared. 37 agree (26 PASS/PASS,
  11 FAIL/FAIL) and 26 disagree:
  - 2 guard FAIL, ours PASS: 168-s001 (revoked) and 005-s001.
  - 8 guard REVIEW, ours FAIL: 116-s001..s003 (hook interval -3 became +2 at trumpet tick 111601) and 116-s004..s008
    (clavinet doubling moved from -24 to -36).
  - 16 guard PASS, ours FAIL. 11 of these are doublings moved by an octave in another lane: 004-s005,
    054-s001..s005, 016-s001..s002 and 193-s002..s004. The guard reads only the lead's top line, which is the 063
    case. 5 are pitch changes in the other lanes' notes that the guard does not read: 004-s006..s007,
    032-s005 (revoked), 032-s008 and 091-s009.
- Planted cases: 72 compared, 54 agree, 18 disagree:
  - 12 "hook note 2 ticks late" cases. The guard fails them; ours passes, because under decision 128 timing is
    allowed and a 2-tick move inside a hook is not a pitch or interval change.
  - 3 "free lead +1" cases (005, 091, 129). The guard fails them; ours passes, which is research's own expected
    result.
  - 3 "whole lead +12" cases. Ours fails 004 and 116 on the bass doubling, which research's expectation allows
    ("PASS or doubling FAIL"). Ours passes 129, where the guard fails.
- Music's local checks on 129, 103 and 063 were skipped on the lead's instruction: those titles were revoked or
  rebuilt under RG7.
