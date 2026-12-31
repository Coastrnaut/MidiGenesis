# Research: MG-5403

Program used: the drop of `fc642405e1`, no build. Runs: `midigenesis_ws compose DIR ... --rounds 0 --json`, then `export --format mgproj`;
the uncut song: `midigenesis generate --project`. Code read at `61ca852466`.

## R1 What is cut today

"Cut" = the note starts 1 to 20 ticks before a section and ends exactly on its first tick. For the first five songs each of these notes
was found again in the uncut song, there with its whole length. For the default songs there is no command that gives the uncut song;
there the exact end on the line is the only sign.

| Song | Cut early first notes | `clipped_notes` today | Checked against the uncut song |
|---|---|---|---|
| synthwave A:8,B:8 seed 7 | 6 | 11 | yes |
| ambient A:8,B:8 seed 7 | 8 | 10 | yes |
| baroque_fugue A:8,B:8 seed 7 | 1 | 3 | yes |
| baroque_fugue A:8,B:2 seed 7 | 1 | 3 | yes |
| chorale A:3,B:5 seed 3 | 1 | 1 | yes |
| default song (seed 2026) | 27 | 47 | no |
| default song, seed 7 | 22 | 36 | no |
| default song, seed 1 | 16 | 34 | no |
| default song, seed 8 | 7 | 26 | no |
| default song, seed 9 | 12 | 36 | no |

Together 101. Examples: ambient pad 60 at 15355: 15365 ticks become 5; synthwave pad 52 at 15359: 3883 become 1.

In the five compared songs no early first note sounds over the end of its own section.

## R2 Decision: section starts only

- **Decision**: the rule is used where a new section starts, not at a part boundary inside a section.
- **Rationale**: inside a section these notes are whole today (46 to 64 of them in each default song with sections longer than eight
  bars). Moving them to the next part changes only the order in which notes get their ids. That would change hashes of songs that sound
  the same, and the last bar of some parts, which a paid run sees.
- **Why the fault cannot happen there in a composed song**: `windowPatch` in `full_song_workflow.cpp` shortens a note only at the end of
  the section and never looks at the end of the part. The last bar a part may write reaches as far as its notes sound, up to the end of
  the section. So the check lets the whole note through. Case `parts` of `early_note_check` holds this: a note 5 ticks before an inner
  boundary with a length of 900 stays whole.
- **Not covered**: inside a section, when one part comes from a provider and the next from the program, the early first note still goes
  with the part before. Only the paid test tool can mix parts like this; the product composes offline.
- **Alternatives**: every part boundary (more golden changes, no audible gain); a stored written place (exact, but changes the bytes of
  every song).

## R3 Golden values

Method: every test file that runs the composer was searched for a 64-digit hash; each song was then composed with the drop and looked at
for cut early first notes. The hash of the drop equals the golden value in the lines marked "same", so the reading is of the right song.

| Test | Value now | Song | Changes because |
|---|---|---|---|
| `core.engine_that_played.compose_draft` | `055e52ead85f...` (same) | baroque_fugue A:8,B:2 seed 7, rounds 0 | piano 53 at 15358: 2 ticks become 242 |
| same | `5cfd3d4dee65...` (same) | baroque_fugue A:8,B:8 seed 7, rounds 0 | same note |
| same | `839487193ebc...` | A:8,B:2, rounds 3 | starts from the first song |
| `core.revision_route_compose`, journey song (`compose_route_check.cpp:106`) | `621b47bea0c4...` (same) | default song, seed 7 | 22 notes |
| same, earlier theme rule (`:105`) | `58b4b84fb023...` | default song, seed 7 | the same song but for six lead notes |
| journeys `cli.txt:45`, `mcp.txt:14,23` | `621b47bea0c4...` | default song, seed 7 | 22 notes |
| journeys, promoted song (`cli.txt`, `mcp.txt`) | `bae5f3ba2540...`, `ea9b7f2d7009...` | the same, on main | follows |
| `fullsong.fsa_resume_identity` (`defaults-identity.json`, pinned in `pins-manifest.json`) | `6334836003dd...` (both variants) | default song, seed 2026, first part of each track by a mock | 27 notes |

- **Stay**: `requests_sha256` of `plan_only` (`1443b1e2508d...`): the request text holds no notes. The value of `tool_use`
  (`86990b6f1db2...`) holds tool results that read the draft, so it can change; only a run tells.
- **Stay**: the note counts (6928; lead 942 and 948), since no note is lost or added.
- **To read again after the first run**: T038 in the same `compose_draft` case (chorale A:3,B:5, bars left by the review). The lead's
  note at 5759 moves the rating of the review, so its bars must be taken from the notes again.
- **Not found**: a golden MIDI file, a chart or an owner song that is made by this composer in a test. `generate` does not go through
  parts, so its goldens (`94876337d498...`) stay.
- The value in `defaults-identity.json` is of the class `determinism`: it never changes in place. MG-2166 and MG-3844 did change it in place.
  This time a **new version** stands beside the old one. Plan, not done (both files wait for the owner's yes):
  1. `defaults-identity.json`: in both variants `final_hash` gets the new value, and a new key `earlier` holds
     `[{"final_hash": "6334836003dd...", "until": "MG-5403"}]`. The test reads `final_hash` as today and needs no change.
  2. `pins-manifest.json`: `values` keeps `6334836003dd...` and gets the new value, `count` goes from 4 to 6, and the reason names MG-5403.
     If the first run shows another `86990b6f1db2...`, it is treated the same way (`count` 7).
  3. The new value comes from the first run of the test, written in by hand. `MG1127_WRITE_GOLDEN=1` would drop `earlier`; the README of the
     fixture says so then.

## R4 An interrupted compose

- **Offline** (`midigenesis_ws compose`, `song.compose_draft`): there is no "go on". `runFullSongWorkflow` starts from the request and
  from `main`. A stopped compose leaves draft branches; no later compose reads them. Nothing meets at a seam.
- **Inside one run** the uncut song is made once at the start, so all parts follow one rule.
- **Paid test tool** (`real_validation fullsong --checkpoint`): the offline parts are made again from the start, the saved answers are
  served by request hash. The request text and its version (`windowRequestTextSha256`) do not change, and the bars of a part change only
  if an early first note is the one that reaches a later bar than all others. Parts by a provider only: the run goes on as one song, and
  a saved answer for section A stays as it was. Mixed parts with tools: a tool result can hold the longer notes, then the next request
  differs, and the saved answer is refused (`real.replay_diverged`), not sent again. That is today's behaviour for any changed request.
- **Decision**: no version field. A stored rule version would guard a case that does not exist.

## R5 The number 20

Two places hold it today: `HumanizeOptions::maxOffsetTicks` (`generators.h:261`) and `analysis::kOnsetWindowDefault`
(`seam_onset_window.h:22`). A test holds them equal (`album_g147_check.cpp:573`). Decision: `kMaxEarlyTicks` in the new header; both take
it from there. Nothing sets `maxOffsetTicks` to another value today. A caller that does must give the rule the same reach.

## R6 The shared rule and MG-4346

MG-4346 (pending, no spec yet) refuses paid edits because the first hat after the selection starts 2 ticks early. It needs the same
question, "does this note belong to the bar after the line?", but with the looser timing of a chart lane. So the reach is a parameter.
What MG-4346 needs on top (a note the base already has there counts as unchanged) stays in MG-4346.

## R7 Two parts that touch

A part's footprint is the set of bars in which its notes start (`footprintBetween`). Two parts that share a bar are in conflict, and
notes outside the scope's bars are refused. An early first note starts in the bar before. By the rule it belongs to the bar after, so it
is counted there. Otherwise the check would refuse the part, and a harmony part would be compared with the wrong bar of the other parts.

## R8 Together with MG-5404

`regenerate_phrase` (review rounds) still chooses by the start tick. After this change an early first note is long. If a round writes
the first bar of B again, the old long notes stay beside the new ones; if it writes the last bar of A, they are lost. Today the same
happens to notes of a few ticks, so it is hardly heard. Recommendation: join MG-5403 and MG-5404 together.
