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
