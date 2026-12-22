# RP-321: are the music-theory checks right on hand-made cases?

Protocol written on 2026-12-22 at 18:57 EST, before any hand case was run. Results follow below once they exist.
Everything here is exploratory. No registered entry, no claim about any song, and nothing was listened to.
The older page (reading only, with the full check list, the references and the recorded error counts) is this file at
commit `f4a853ac6f`. Its section numbers are used below as "old section N".

## 1. Question

The product has 36 theory checks (old section 2). Ten have an independent reference. 74 hand cases were written on
2026-12-22 and not run. Does each check give the right answer on a planted pass and on a planted fail?

## 2. Inputs

| Input | sha256 (first 16) |
|---|---|
| Old cases, `rp321-theory-cases.tsv`, 74 rows | 1b7e47c19630a00d |
| `midigenesis_ws.exe`, copy of build `37b6567bed` | 84758f11feda6888 |
| `midigenesis_mcp.exe`, same build | 2b6d972496f8f89f |
| Held source: Herremans and Sorensen 2013, text of the PDF | 2d93a152e17a776b |
| Held source: Temperley 2011, text of the PDF | 6bd018b0d1b3a548 |
| Case data, `cases.py` | 39f207a2e26f8327 |
| Expected answers, `expect.py` | ad27b25c9a6041c9 |
| Runner, `run.py` with `mcp.py` | 2e7318271ea2f461, 17028fabefa0447e |
| Scorer, `score.py`; run comparison, `compare.py` | fbf93d89f985486a, 2b7c0f5491922ca2 |
| Arithmetic of the cases, `verify.py`; table writer, `mktsv.py` | 221248811ea61271, 8c8c7efd148d6a13 |

The scripts and outputs are in `C:/GIT/MidiGenesis-tmp/research-r/runs-25/`. The new table is
`rp321-theory-cases-run.tsv`: 92 scored rows from 87 case ids, plus 12 cases that no command reaches.
Huron 2001, Open Music Theory v1 and Hutchinson were read only through the project's own notes in
`theory-definitions.md`. Those three texts are not held, so a fault in the notes would not show here.

## 3. Cases checked before the run

`verify.py` works out intervals and motion from the notes with its own code. No case had an arithmetic fault.
Four cases had an expected answer that no source supports. They were changed before the first run:

| Case | Change | Why |
|---|---|---|
| CP06 | "No fault" became "fault"; "no fault" is now the second answer | Fifths with an octave shift of both voices. Only a project rule excuses them |
| MV03 | The same | The same |
| MV04 | Not scored | Fifths across a rest. Only a project rule decides this |
| DP02 | Not scored | Diminished to perfect fifth between upper voices. No held source allows or forbids it by name |

Changes of route or wording, not of the expected answer:

- CP03 became two cases, because the search stops at the first fault. CP09 became CP09b, inside the search range.
- CP08 also holds a direct octave at the last step. Only the melodic tritone is scored.
- CP07 and CP11 lost their second answer: the held 2013 paper decides both. FN04 gained a source (Temperley 2011).
- CA09 and CA10 also go through `cad.type` as CA09x and CA10x, because no command calls the section cadence.
- For the chord labeller, four bars of C major come first, so that the program finds the key.

Still without a held source: CP16 to CP18, FN01 to FN03 and all instrument ranges (IN01 to IN06). They are run and
counted apart. FN01 and FN02 are not blind: a trial of the tool on 22 December showed ii as predominant and iii as tonic.

**New cases.** Exactly ten checks had no case, so all ten got two (N01 to N20) and no choice by use was needed. The key
estimate got a third (N15b, minor).

## 4. How each check is reached

| Cases | Command |
|---|---|
| N01 to N14 | `midigenesis_ws studio theory check --notes FILE --json` |
| MV, DP, LT, CA07, CA09x, CA10x, CL, IN, N17, N18 | `midigenesis_ws studio theory check --input FILE --details --json` |
| N15, N15b, N16 | `midigenesis_ws studio theory key --input FILE --mode notes_only --profile kk` (and `temperley`) `--bass-weight 1 --json` |
| CP, IC | MCP `melody.counterpoint` with `show_rejects`: was this step refused, and by which rule? Seeds 1 to 80 until the step is visited |
| CP16 to CP18 | The same tool, seeds 1 to 60: its count of soft remarks against an own count, line by line |
| CA01 to CA06 | MCP `mgl.validate` with each of the four cadence goals; the accepted goal is the product's name |
| FN | MCP `harmony.progression`, six styles, three scales, 36 calls per style; the function it prints |

No command reaches CP12, CP13, CP19, CP20, CA08 to CA10, FN05, IN07, IN08 and the two articulation cases (N19, N20).

## 5. Pass rule

- A fault case is right when the named check reports exactly the expected place. A clean case is right when it is silent.
  A label case is right when the name matches.
- "Second answer" is counted apart. It is not an error and not a pass.
- A check is "right on both" only if it has at least one right fault case, one right clean case, and no wrong case.
- With one or two cases for each check no error rate can be estimated. The answer can only be "right on these cases",
  "wrong on this case" or "not reached".

**Controls.** (a) The scorer on made-up answers: a check that is always silent and a check that always reports must both
fail. Done before this page: silent gives 30 missed and 5 second answers of 35; always reporting gives 27 false alarms
of 27. (b) Two planted cases with a wrong expected answer (PL1, PL2) must come out as "missed" and "false alarm".
(c) Everything runs twice in new folders; any difference in any byte voids the result until explained. (d) A third run
moves every note, key and chord up three semitones. The verdicts must stay the same. Instrument ranges are left out of it.

## 6. Funk

Five figures are run and described, not scored: a dominant-seventh vamp (FK1), sliding ninth chords (FK2), a bass and
guitar riff in octaves (FK3), sliding power chords (FK4) and a two-chord dorian vamp (FK5). Common-practice rules forbid
most of what is in them. A mark there is not a fault of the music. No held source describes funk part-writing, so the
statement that these figures are ordinary funk practice is general knowledge, not a cited fact.
