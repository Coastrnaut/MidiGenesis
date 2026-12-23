# Faults known only from reading the code, first half: do they happen? (group R39)

2026-12-22, started 19:57 EST. Items: RP-605, RP-733, RP-460, RP-407, RP-474, RP-512, RP-534, RP-571, RP-713.
Exploratory. No registered entry. No model, no network, no audio. Nothing was listened to.

## Question

Nine research items say "needs engineering" on the strength of code reading. Does each fault happen when the program is run?

## Program

Drop `build-proto-c1605ffea8`, copied to `C:/GIT/MidiGenesis-tmp/research-r/runs-39/bin`, checked with its SHA256SUMS:
`midigenesis.exe`, `midigenesis_ws.exe`, `midigenesis_mcp.exe`, and `mg_core_tests.exe` only for its `lab_tool run` command,
because the discovery lab has no other command. The drop is not on main. Main (ddf6e82066) is compared by reading only.

## Rules, fixed before the first result

- Verdicts: **happens**, **does not happen**, **fixed since** (gone on main, by reading), **cannot be reached** (no command
  reaches the code; the window was not driven).
- "Happens" needs the fault in the test input, twice with the same output, and no fault in the control.
- A control that shows the fault too makes the verdict "open", not "happens".
- All inputs are made up for this page, except the presets of the program.

## Tests

| Item | Claim | Test input | Fault shown by | Control (must not show it) |
|---|---|---|---|---|
| RP-605 | swing puts a grace note after its main note | (a) MCP `rhythm.groove`, notes at ticks 240 and 300, `swing_8th` 1.0. (b) `generate --preset jazz --strategy lead=ornamented_phrase`, seeds 1 to 5 | (a) grace starts later than its main note. (b) lead has a short note that starts 1 to 20 ticks after a longer one | (a) amount 0.25. (b) preset pop, same strategy and seeds |
| RP-733 | "sharp" asks for an arpeggio | `generate --prompt "jazz in C sharp minor"` with `--read-back` and as a file | an arpeggio part; preset parts gone | "jazz in D minor", "jazz in C# minor"; "arp in D minor" must have one |
| RP-460 | some plan edits are lost | headless `studio song create` with a brief key of "F#m", and with sections renamed against the plan | the edit is missing and no message | key "F# minor" |
| RP-407 | melody questions spend candidates on rhythm-only strategies; a failed cycle names no blocking target | `lab_tool run` with a stepwise-melody question on category sequence; one brief with an unreachable target | rhythm-only strategies evaluated without a warning; report without the blocking target | a brief limited to one melody strategy; a brief that succeeds |
| RP-474 | two commands, two composite scores | one-track song without leaps: `analyze --weights pop` and `studio analyze --composite --weights pop` | scores differ | a three-track song with leaps: scores equal |
| RP-512 | the revision loop forgets what it repaired | `compose --rounds 3`, presets pop, jazz, techno, seeds 1 to 4; then `studio critique run` on the start and on each kept step | a finding present before step k, absent after it, present again after a later kept step | the same comparison on one version measured twice |
| RP-534 | returns moved along the scale are missed | theme C D E F G and `TRANSFORM DIATONIC 2`; `studio lab detect`, both detectors | no full match at the return | `TRANSFORM TRANSPOSE 2` must be a full match |
| RP-571 | recurrence is shown without the rate expected by chance | the same song; `melody recurrence`, `lab detect`, `analyze --all` theme check | no field for chance or baseline in the output | `album motif-map` must have one |
| RP-713 | normal score with nothing to measure | one small song for each of six metrics | a number, not unknown | an ordinary song where the thing exists |

Planted failure for my own checks: the script must report "fault" on a hand-made inverted pair and "no fault" on a correct
pair, before it reads program output.

For RP-512 a count of 0 returns does not refute the claim: it only says that these 12 songs did not show it.

## Changes from the older pages

None of the source pages has a run protocol for these claims. RP-733 and RP-534 were already seen in runs of older drops
(`rp409-rp760-briefs-and-workflows.md:134`, `rp640-rp641-planted-songs.md:165`); here they are repeated on this drop.

## Results (runs 20:05 to 20:22 EST)

W is the work folder, `$P` = `midigenesis.exe`, `$WS` = `midigenesis_ws.exe`. All commands ran from `W/in`, `W/lab`, `W/loop` or
`W/plan`. Every main case ran twice with the same notes or the same result; ids and times differ, as they must.

| Item | Verdict | What was seen | Control | Owner on main |
|---|---|---|---|---|
| RP-605 | **happens** by MCP and pipeline; in finished songs the pair is struck together instead | see below | clean | MG-3951, pending |
| RP-733 | **happens** | "jazz in C sharp minor" gives drums, bass, lead, arpeggio; the piano is gone; read-back says `stated "arp"` | "C# minor" and "D minor": piano, no arpeggio | MG-3948, pending |
| RP-460, key | **happens** | brief key "E": the song is in C major, no warning | "E major" and "F# minor" are kept; "F#m" is refused with a message | MG-3986, pending |
| RP-460, window edits | **cannot be reached** by command | saved edit lost, fields without effect, typed tempo replaced: only in the studio window; code unchanged on main | none | MG-3985, MG-3987, MG-3988, pending |
| RP-407, strategies | **happens** | the stepwise-lead question evaluates all 24 "sequence" strategies, 8 of them made for rhythm or accents by name; no warning | one-strategy brief: none | none |
| RP-407, blocking target | **happens** for a pair; half true for one target | c03: 6 of 38 inside syncopation, 2 inside entropy, 0 inside both; the report says only "not successful" | a successful brief | MG-3981, pending |
| RP-474 | **happens** | one part without leaps: 0.6890 against 0.6717; on one pitch 0.6977 against 0.6810 | three parts 0.7081 and a pop song 0.6942: equal | MG-3961, pending |
| RP-512 | **open**: not seen | 0 findings came back in 5 loops with two or more kept steps | base measured twice: same | MG-3957, pending |
| RP-534 | **happens** | the return two scale steps up is three fragments of score 0.286, with both detectors | two semitones up: one full match, `transposed`, 1.0 | MG-3964 (report score: MG-4041), pending |
| RP-571 | **happens** | `melody recurrence`, `lab detect` and the theme check print no chance or baseline field | `album motif-map` prints one | MG-3965, pending |
| RP-713 | **happens** in 6 of 6 metrics | see below | see below | MG-3962 (five), MG-1105 (energy arc), pending |

No fault is fixed on main ddf6e82066. That is by reading: the lines named in the owners' entries are still there.

### Commands

- RP-605: `python -I mcp.py '{"seed":1,"bars":1,"template":"swing_8th","amount":1.0,"notes":[{"start":240,"duration":60,"pitch":76},{"start":300,"duration":180,"pitch":74}]}' rhythm.groove`;
  `$P pipeline pipe.json --seed N --out F.mid`; `$P generate --preset jazz --strategy lead=ornamented_phrase --seed N --out F.mid`
- RP-733: `$P generate --prompt "jazz in C sharp minor" --read-back`, and the same with `--seed 1 --out F.mid`
- RP-460: `$WS studio song create --brief k3.json --until generate --project DIR --seed 1 --json` (k3.json has key "E")
- RP-407: `mg_core_tests.exe lab_tool run c04/brief.json --out-dir D` (also c03, unreach, control1)
- RP-474, RP-713: `$P analyze step1.p.mgproj --weights pop`; `$WS studio analyze --input step1.p.mgproj --all --composite --weights pop --json`
- RP-512: `$WS compose DIR --preset pop --seed N --form verse:8,chorus:8 --rounds 3 --json`; `$WS studio critique run --project DIR --branch B --json`
- RP-534: `$WS studio lab detect --song theme_dia2.p.mgproj --detector motif --motif-track LEAD --motif-bar 1 --motif-bars 2 --json`
- RP-571: `$WS studio melody recurrence --input step1.p.mgproj --json`

### RP-605, three routes

- MCP: grace 240 and main note 300 become 320 and 300 (swing), 360 and 300 (shuffle). At amount 0.25: 260 and 300, in order.
- Pipeline, `ornamented_phrase` then `swing_8th` 1.0, seeds 1 to 5: 39 inverted pairs (8, 5, 9, 7, 10). At 0.25: 0.
- Finished jazz songs, seeds 1 to 5: 0 inverted pairs. By the fixed rule the fault does **not** show there.
- **Not planned:** in those jazz songs 31 of 66 ornament pairs start on the same tick, so the grace note no longer comes first.
  In the pop control it is 0 of 348. By reading, `humanize` (`rhythm_arrangement.cpp:948`, "never reorder") pulls the main note
  up to the late grace note. MG-3951 names the order fault only; its test should add this case.

### RP-460, key

The same brief with "E major" gives E major. With "E" the draft stays in C major. `keyFromText`
(`src/composer/ai_song_flow.cpp:130`) needs a space, but the brief reader accepts "E". The plan's comparison row reads
"E, C major, changed" in both cases, so it does not tell the good song from the bad one. MG-3986 speaks of edits in the plan editor;
this shows that a brief file reaches the same fault. Renamed sections were not lost silently: the program said that it kept the
plan's own sections.

### RP-407, two corrections to the claim

- Rhythm strategies are not useless here: `padovan_rhythm` and `rudin_shapiro_accents` were inside both bands. "Cannot answer" is
  too strong; "no label that tells them apart" is right. All 24 have the role lead and the category sequence.
- With one unreachable target the report does name it, but as a band that "does not separate the candidates", not as the blocker.

### RP-713, values with nothing to measure

| Metric | Song | Value | Ordinary song |
|---|---|---|---|
| harmony.harmonic_rhythm_regularity | one chord in one bar | 1.0 | 0.736 |
| melody.stepwise_ratio | melody on one pitch | 0.0 | 0.585 |
| arrangement.register_collisions | one part | 0.0 | 0.316 (pop song) |
| arrangement.density_balance | one part | 1.0 | 0.526 |
| expression.dynamic_arc_fit | flat energy | 0.5 | 1.0 |
| longform.energy_arc_fit | flat energy | 0.5 | 0.748 (pop song) |

`leap_recovery` and `role_separation` now say unknown in the same songs (MG-3527 works).

### RP-512, why it stays open

The 12 planned songs gave one loop with two or more kept steps, too few. **Not planned:** 20 more pop songs (seeds 5 to 24) gave four
more, and 8 development plans were run for up to 8 steps in one call (`studio lab critique-loop --mode loop --rounds 8 --seed 1`, once
each; 3 had two or more kept steps). No finding came back and none was repaired twice. So the memory is missing by reading, but its
effect was not seen. The planted second candidate of MG-3957 AC-1 cannot be given to any command. 0 of 5 is weak: the
exact 95% upper limit is 52%.

## Changes from the protocol

- The first theme songs had two sections, and the theme started again in each, so both returns were exact copies. Both were
  replaced by one section of four bars before the verdict.
- The planned key test used "F#m". It is refused with a message, so "E" was added. "E" decides the verdict and was not planned.
- `compose` has no `--bars`; `--form verse:8,chorus:8` was used.
- The script hashes below were written after the runs, not before. The checks inside `grace.py` and `loop.py` test a planted pair and
  a planted return at every start.
- The studio analysis had different bytes on a second run because of version ids; its report and composite were the same.

## Not checked

The studio window (RP-460, three faults). Whether anybody would hear any of this. Main itself: only read, not run. How often users meet
these cases. RP-605 with other presets that swing. The paper texts hold no sentence that these results contradict (searched by
word in `manuscript.md` and `technical-report.md`).

## Hashes (sha256, first 16)

an.py bb3fdd4e6add87f1, mcp.py f65b22c1de278901, grace.py 5ca117521d935d89, grace2.py f935272c0fdf77f1, loop.py 4a7a6ff2d8d45f05,
comp.sh ecf3038fdbef03cb, ext.sh e6394d96299d5fac, theme_dia2.mgl b2c5cd099b5c17c1, theme_trn2.mgl 60ea9c369b3b9a81,
leaps3.mgl 91b1dbc6f7314aa8, step1.mgl 1dc5300ecda26772, flat1.mgl b475933f499284b7, one.mgl e7108cf14d9b96d2,
pipe.json 878cee2c8441509e, unreach/brief.json ad2242eb97652f38, k3.json ff7f24e62f81d85b.
