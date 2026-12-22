# RP-270: does infill use both neighbouring sections?

Desk study, 2026-12-22 (EST). Claim text read on this branch; product code read at origin/main `e6a6f24ae1` with
`git show`. Nothing was built or run, so the behaviour below is read from code, not measured. The claim was not changed.

## Answer

**C17-R3 can stay as worded. It does not depend on running the fixture.** The current text says that *spans* can be
generated from both neighbouring passages, and limits this itself: "shown at phrase scale, 4-bar gaps and 16-bar crops,
not at section transitions". It rests on published models (Chang, Pati, Tan) and says nothing about what MidiGenesis
does. The ledger question quotes an older, wider form: "section *seams* can be generated conditioned on both
neighbouring sections". That form should not come back; no source or product result here supports it.

**In the product, the default infill does not use the notes after the gap.** It can use the *chord* where the gap ends,
but only with certain engines or options. Any future sentence saying that MidiGenesis writes seams from both sides would
depend on the fixture and, by this reading, would fail for the default path.

## What today's code sees after the gap

| Route | What it reads after the gap | Can that change the new notes? |
|---|---|---|
| Default regeneration (`regenerateRegion`, `src/generators/edit.cpp:552-745`) | The engine gets the song's whole chord list; the pitch limits come from all notes of the track | Not by cadence with the default melody engine `contour_arch`, which looks up chords at its own notes. Yes with `tr_pivot_bridge` and `tr_motif_pickup`, which look up the chord at the gap's end (`src/generators/transition_generation.cpp:60-65, 144-192`) |
| Context option (`--context`; also in the MCP tool and the variants panel) | One bar after the gap, or a chosen later section: chord, nearest own note, other parts' onsets (`src/generators/region_context.cpp:90-103`) | **No, when the left side has music.** `applyContext` (lines 112-168) uses a note held over from the left and the chords *inside* the gap's last beat. It never reads the stored right-hand chord, note or onsets, only whether a side exists |
| Motif option | Nothing: the motif comes from the left side (`src/generators/motif_context.cpp:33-45`) | No |
| Form-aware option (`formAware`, MG-2719) | Whether a section starts at the gap's end, and the chord there | Yes: the last pitched note moves to a scale step beside that chord's root. No command, tool or window sets this option on main; only tests do |
| Model-written section edit (`src/ai/verbs.cpp:629-710`) | One bar before and one after, for the chosen parts, plus the whole chart | The model is shown both sides. Whether it uses them is unmeasured |

Two side effects could be mistaken for conditioning. A higher or lower note on the right widens the pitch limits. With
nothing on the left, the mere presence of music on the right switches the context step on. The fixture blocks both.

The join report (`joinDiagnostic`) does read the note after the gap, but it only describes the join. The existing check
(`tests/core_standalone/region_context_check.cpp`) uses one fixed right side, so it cannot show dependence on the right.
Its spec says that regeneration "reads the chord after the scope". That is true of the reading, not of the notes.

E17 does not answer this question either. It compared section-end cadences between two engine modes and found no
difference in 24 of 24 songs; it never varied the right-hand side.

## Fixture specification

**Song.** 16 bars, 4/4, 480 ticks per quarter, C major, one tempo. Verse: bars 1-8. Chorus: bars 9-16. Parts: Lead and
Bass. No locks, no pad and bass guard, no tension value.

**Fixed left side.** Bars 1-6 are byte-identical in every case: one chord a bar (C, Am, F, G, C, Am), with at least four
Lead notes in bar 6 and none held into bar 7. The Lead's lowest note (C4) and highest note (C6) both stand in bars 1-6,
so the right side can never change the pitch limits.

**Gap.** Lead, bars 7-8, the last two bars of the verse. Fixed chords: Dm in bar 7, F in bar 8. The Bass is fixed.

**Two right sides.** They differ only in bar 9; bars 10-16 are identical.

| Variant | Bar 9 chord | First Lead note, bar 9 beat 1 | Arrival | Steps beside the root |
|---|---|---|---|---|
| X | C | C5 | plagal, F to C | B or D |
| Y | G | G4 | half cadence, F to G | F or A |

The two sets of neighbouring steps share no note, so one last note cannot suit both. (Going from G to C or to Am would
not work: B lies beside both roots.) The Bass in bar 9 plays the chord root. All chord and note rows are written by hand.

**Seeds.** 1 to 20, the same list for X and Y. The engines are deterministic, so 20 seeds are a search for any
difference, not a statistical sample.

**Arms.**

| Arm | Setting | Expected from the code |
|---|---|---|
| A1 | `contour_arch`, no option | X and Y give the same gap notes |
| A2 | `contour_arch`, context option | the same gap notes |
| A3 | `contour_arch`, context option with section 2 chosen | the same gap notes |
| A4 | `tr_motif_pickup`, no option | different; last note beside the arrival root |
| A5 | `contour_arch`, form-aware option | different; last note beside the arrival root |

A5 needs a core test, because no command offers the option. A refused seed (for example `transition.infeasible`) is
listed and never replaced. A model-written arm is left out: it needs an approved run and repeated answers.

**Check 1: does the output depend on the right side?** For each arm and seed, compare the gap's Lead notes (start,
length, pitch, velocity) for X and Y, without note ids. Record the number of seeds that differ. Controls: X run twice
must match exactly; seeds 1 and 2 must differ in A1; everything outside the gap must be unchanged.

**Check 2: does the join fit the side it was made for?** A separate small script reads only the exported MIDI files and
the hand table above. It must not call the join report, the seam metrics or any other product check. It takes the last
Lead note before bar 9 and asks whether it lies beside the arrival root. Each gap is scored twice: against its own right
side, and against the other one. Planted cases first: a gap ending on B must pass X and fail Y, and one ending on A must
fail X and pass Y.

**Reading the result, per arm.**

| Check 1 | Check 2 | Verdict |
|---|---|---|
| no seed differs | any | No dependence found at these seeds; the arm may not be called conditioned on the right side |
| some seeds differ | own side fits more often than the other side | Conditioned on the arrival chord, for this arm and fixture only |
| some seeds differ | own side fits no more often | It depends on the right side, but not in a way that fits the join |

To separate the chord from the notes, repeat A4 and A5 with only bar 9's chord changed, then with only its Lead and Bass
notes changed. By the code, only the chord matters. "Conditioned on the next section" would then overstate it; "on the
chord where the next section starts" would be right.

**What it cannot show.** One hand-made song, one key, one gap length and one part. It says nothing about whether a seam
sounds good, and nothing about other engines.

## Effect on C17-R3

- **Now:** keep the wording. The ledger's "kept or narrowed" test was written for the older wording, and the narrowing
  has already been made.
- **After a run:** no fixture result changes the literature part. It decides only what may be said about the product.
- RP-270's acceptance asks for a run. This note supplies the specification, so the item should **stay open** until the
  fixture runs or the acceptance is changed.

## Open points

- The argument paragraph under C17-R3 says a CADENCE goal "changes no notes", citing `src/mgl/directives.cpp:258-266`.
  On main, the compiler calls `applyCadence` on the notes (`src/mgl/compiler.cpp:839-844`;
  `src/mgl/directives.cpp:566`). The sentence may hold for the paper's pinned build, which was not checked here. It needs
  a "pinned build" label or a correction by the claim's owner.
- For engineering, a finding and not a request: the context step gathers the right-hand chord, note and onsets but does
  not use them. Either use them or say so in the option's help text.
- Engines outside the table were searched for look-ahead by pattern only, not read one by one.
