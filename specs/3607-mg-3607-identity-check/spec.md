# MG-3607 · Prove a manual chart edit keeps its parent's identity

Tool request from the Music session, which owns the funk titles. Owner decision 108 (contract A) and rule 8C apply:
an explicitly supplied edit of any existing part may change the pitch of lead notes away from the hook anchors, and
no onset may move. Every changed phrase needs its own identity proof; a section-wide average never replaces one.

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
  "required": ["attacks", "timing", "anchors", "outside", "controls", "conductor"],
  "phrases": [
    {"id": "hook-1", "lane": "LEAD", "start": 0, "end": 7680, "fields": ["pitch"], "link": "hook",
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
- `required` lists the checks that decide the verdict. Absent: all six known checks. A name that is not one of the six
  is reported as a check with status `unknown`.
- A phrase is a half-open tick span `[start, end)` of one lane. `id` is unique. `fields` lists what may differ on
  non-anchor attacks inside the span: `pitch`, `velocity` (default `["pitch"]`). `link` names a group of returns.
- A lane is named by its exact MIDI track name or by the dialect's lane code (for example `LEAD` maps to its track).
- Anchor kinds: `motif_head`, `entry`, `exit` (one lane), `unison`, `kick_bass`, `handoff` (two events: the second at
  `with_lane`, `with_tick`, default the same tick). `lane` defaults to the phrase lane. An optional `pitch` picks one
  attack of a chord; without it every attack of the lane at that tick is protected. `entry` and `exit` must be the
  first and last attack onset of the phrase in the parent.
- Unknown keys, a malformed value or a duplicate phrase id are a parse error (exit 4) and nothing is judged.

## Requirements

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

## Success criteria (synthetic fixtures under tests/fixtures/chart/identity/)

- SC-1. (a) A pitch-only lead edit away from the anchors, inside a declared phrase, passes.
- SC-2. (b) Changing an anchor's pitch fails and names that anchor's lane and tick with before and after pitch.
- SC-3. (c) Each of: onset shift, release shift, attack added, deleted, split, merged, and lane reassignment fails with
  the matching kind.
- SC-4. (d) Two linked returns where only one breaks: each phrase has its own proof and status and the group fails.
- SC-5. (e) A pitch change outside every phrase fails `outside`, and the outside hashes are equal for the passing case.
- SC-6. An unknown required check and an unresolved anchor give `unknown`, never `pass`. Two runs give identical bytes;
  the MCP tool equals the core object.

## Assumptions

- Music's private 103 and 129 fixtures are not committed; they may be run later from MidiGenesis-tmp.
- No studio row is added: the studio `chart check` output contract (MG-3593) stays unchanged, and the top-level CLI
  plus MCP cover the request.
