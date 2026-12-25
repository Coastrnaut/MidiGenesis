# Lessons from revising funk MIDI

## Compare like with like

- Check what can change the result before spending time on dynamics. On the 193 remaining V2 charts, holding the lead's share of stepwise movement fixed put the optimistic chart limit below 90 every time. On 153 of them, repeating a recognizable figure and keeping the players in separate registers also mattered. Compare the exposed call with its answers across sections before changing a repeated part.
- Count the top note at each attack on the chosen lead. One or two semitones count as a step, and repeated pitches drop out of the denominator. In *Early Postcard*, 139 electric-piano notes gave 76 attacks. Stepwise moves rose from 27 of 75 to 62 of 65 with the same 76 attacks.
- Listen for the returning figure before narrowing a leap. In *Hidden Corner Store*, changing just the seventh tenor note in Vamp A raised the step count from 99 to 101 but reduced motif recurrence by four percentage points. The chart lost 0.51 points. The linked tenor edits kept the main call, raised both measures and gained 5.51 chart points.
- Test a call and its return together before rejecting either. In *Early Postcard*, changing the four opening piano notes of either call alone took the chart from 81.02 to 79.77. Changing both calls together reached 81.52. Selecting the eight landings with `lead_moves_over_two` and the specified key mapping reproduced the exact chart and MIDI hashes of the direct edits.
- Keep the original and the leading take when comparing a group of changes. Eight linked alternatives for *Early Postcard* ranked in the same order when we deferred all optional checks instead of running some of them. That verified the winning files. It did not establish which edits earned the gain.
- Pick the comparison from the song. Keep one reference take and test two ways of fixing the same problem. Match loudness and listen to both the exposed phrase and its full-band return. Recheck the exported notes outside the edit before crediting a score gain to it.
- Recompile the unchanged chart first. Older MIDI files can lose the mode. Pin the same lead for both versions. Automatic detection picked scratch guitar over the electric piano on *Porch Light Arithmetic*.
- Compare unrounded values within the same analyzer. Check coverage before treating a chart–MIDI gap as an export error. MIDI assigns neutral section energy where chart analysis excludes it. Short leads can also lose melody measurements in chart analysis.
- Check the ordered MIDI track names as well as the note count. The native `shape` round trip dropped empty tracks, so the bass could land in slot 6 instead of 8. For the fixed funk kit, verify a conductor followed by all 27 named lanes.
- Check flagged notes against the local chord. In *Hinge and Pivot*, the organ F belongs to G7 even though it falls outside A Mixolydian. Releasing it earlier kept the seventh and cleared the clavinet response.
- Check what the analyzer rewards before repeating a pass. Timing and dynamics cannot change the measured recurrence of an unchanged melody. A hook passed between horns can sound familiar even when the trumpet alone rarely repeats it.
- Before repeating a test, hold one measurement fixed and give the others their best values within the shared rhythm and velocity limits. If that still misses the goal, check how the fixed measurement was computed and whether changing it would serve the song.
- Confirm that the same player enters in both comparison windows. In *Dusty Tram* the synth has two attacks in the second bar of Hook 2 and none in the corresponding bars of Hook 1 and Final Hook. Match the entrance by ear or by motif before comparing the balance.
- Keep the original riff for comparison when changing its contour. In *Back-Street Teacup*, holding the intro and breakdown in their original register made the higher scratch guitar stand out when the drums returned.

## Read back the MIDI

- Compare the same phrase with the rhythm section held fixed, then move the bass separately. In *Porch Light Arithmetic* the same piano answers worked with three different bass placements. The scores tied, so compare the exposed bass pickup and the kick at the return.
- Check the order of simultaneous notes outside the edited bar. In *Hinge and Pivot*, moving an early guitar chord changed the order of a later chord even though its pitches and timing stayed the same. Keep the protected-event check and try a narrower edit.
- Treat the two hands of a chord as a group when testing reversions. In *Hinge and Pivot* restoring only one voice put both hands on the same clavinet key at tick 83764. The linked edit passed, but the single-voice comparison could not establish a separate effect.
- Keep the quiet playing as a control. On *Hinge and Pivot*, adjusting the placement of the bass in fingered and slap passages let the muted guitar keep all 131 of its softest strokes at their original velocity. Check each section against the kick before combining the placements.
- Count how many times a new key will sound before choosing a register. In *Warm Shortcut*, lifting the strings put fourteen more attacks on an unmeasured key. The brass alternative stayed within the measured range.
- If every release test exceeds the timing limit, check the smallest change the editor actually sampled. On the bridge piano in *Hinge and Pivot*, testing at 3% strength brought the longest shift down to about 7 ms without moving an attack.
- A sparse bar can flag register crowding even when it barely affects the full song. In *Warm Shortcut*, two isolated clavinet voicings left the track median unchanged. The repeating string voicings across the refrains and outro moved it. Check the exposed top voice before keeping a register change.

- Test a section transfer with unchanged notes first. Editable notes use section-local ticks at 480 PPQ. Locked notes crossing the boundary keep absolute ticks. Preserve the source credit and check the entire export, including the order of simultaneous events in later sections.
- If a lead rests during the section under review, use `--lead-section` to identify it where it plays. Keep the same lead for both scores.
- Check related edits separately and together. In *Hinge and Pivot*, two changes moved the guitar’s median pitch only when combined. In a separate trumpet test, dropping any one of four edits kept the gain, but dropping either phrase lost it. Test whole phrases as well as individual notes.
- After a linked edit, restore the exposed attacks and compare again. In *Dusty Tram*, restoring the opening and closing guitar accents left both scores unchanged. Listen for soft mutes against the hi-hat before keeping a wider velocity range.
- When shifting a phrase, compare the controller value at each attack and the events inside each note. Unchanged automation can still hit a different part of the note. In *Early Paper Route*, pushing the scratch forward and laying it back scored equally. Listen to the handoff against the horns before choosing.
- Check a repeated handoff in context. In *Hinge and Pivot*, a shorter horn tail gave the guitar room to enter. The final doubled attack was intentional. A spacing warning alone cannot distinguish the two.
- For a correction that must reach two matching pickups, use `scope=selection` on their original indices. At low accent strength, rounding left one pickup untouched in *Porch Light Arithmetic*, so `scope=changed` reached only its partner. Check the rule alone before crediting the accent edit.
- Check what disappears with a passing note. A 63 ms bass pickup in *Warm Shortcut* was the only D natural in the song. Removing it changed the chromaticism reading for the whole chart.
- Read the main comparison count separately from the follow-up checks. On *Round Transit* every alternative had a score when the timer stopped, but most checks that omit individual edits were still pending. The ranking was complete, the explanation was partial.
- Check `primary_complete`, then `attribution.groups` and `attribution.events`. With `--seconds 90`, *Dusty Tram* and *Early Paper Route* completed every group comparison while individual checks were still pending.
- When every omission matters, use Review20’s offline `chart_review.py --until-complete --history DIR` in place of `--seconds`. Preserve the build, source hash, exact edit list, lead, credit and plan. After an interruption, use `--resume` with the printed checkpoint. Check for zero pending groups and events, then inspect any unavailable measurements.
- Keep the order of simultaneous notes when reusing prior work. On *Early Paper Route*, applying the section 3 guitar edit last reordered a chord much later. Replaying the original section order preserved both the chord and the score.
- Compare the pitched velocity range before testing more accent curves. In *Dusty Tram*, every curve changed the guitar rebuild, but all produced the same narrower gap between the fifth and ninety-fifth percentiles. A different MIDI file can have the same score.
- Check which attacks set each percentile across the song. In *Early Postcard*, the groove accents and hook accents each left the range unchanged on their own. Together they widened it by one velocity unit. That explained the entire gain, so it said nothing about whether the piano entry was easier to hear.
- Check the written range as well as the sampled keys. In *Warm Shortcut*, lowering the high trumpet answers to an octave above the alto cleared the range warning and kept the gain.

- Put simultaneous notes in one bracketed chord, including octaves and offbeat `N` events. Humanization can stagger separate entries and turn a chord into a string of melody jumps.
- Check the exported duration of a muted bass hit. In a `G` grid the pattern length can carry a ghost into the next attack despite the apostrophe. Shortening the gate cleared those overlaps in *Mirrorball Overtime*.
- Check the bar before an `over` as well. In *Lucky Ice Truck*, the bridge bass tied E2 across the bar line into F#1. Shortening the gate helped the pickups, but the tie itself needed an earlier release.
- Keep a chord in brackets when its notes should land together. Splitting the hands into separate entries on the same step can give each voice different timing and shift other instruments. Compare grouped attacks as well as total notes.
- Swing can delay a pickup past its written start without shortening it. In *Little Streetlight*, shortening the last B1 to `0.8` and adding `r 0.2` kept the next downbeat in place and cleared the overlap.
- On a mono synth, compare each release with the next attack across all pitches. A same-key check missed a one-tick overlap from Eb to F in *Loose Stairwell*.
- Put velocity marks on each line that needs them. A mark on a rest-only line can disappear, and a new `M` line can reset a quiet organ part to velocity 100.
- Place `SWELL` and `BEND` relative to the current bar. A swell starting on step 17 of a 16-step bar vanished on export. Use `BAR 2` and `SWELL 1` for a second-bar fade, then return to `BAR 1`. Check that the first controller event precedes the humanized attack and that the final value resets as intended.
- To put guitar ahead of the band on the first beat, delay the answering parts slightly. A negative guitar offset can cross the section boundary or pull a muted stroke outside its mute window. Check the attack count even when export succeeds.
- Measure swing between the played eighth notes on the same part. A delayed scratch guitar in *Hinge and Pivot* looked like 60% swing against the grid but played at 57% relative to its own pulse.
- Follow `LAYER` and `from` to the receiving patch. Check trigger keys against sample limits and sounding pitches against the harmony. The saved tenor sounds two semitones below its trigger, so its +2 correction preserves the written interval.
- Check held falls separately from stabs. In *Hidden Radiator*, `len=0.78` on the trumpet copy cut two 342-tick falls to 93 ticks. Restoring the copied durations preserved the full bend and reset.
- For a diatonic brass double, subtract seven from the existing `steps` value to lower it an octave. In a seven-note scale, `steps=-5` becomes `steps=-12`. Listen for the trombone masking the bass.
- Check the MIDI hard gate after the last key change, even if every patch key sounds. A brass pad voiced up to C6 can cross the instrument limit when the final hook rises a tone. Invert the top voice and keep the common tones.
- Compare exported attack counts after an octave move. A unison can hide a second note, and a repeated pitch can cut the previous release short. To clear just step 7 of a copied pattern, use `CLEAR 1:7-7`. The shorter `CLEAR 1:7` also removed a later guitar stroke.
- Compare the median velocity of the written backbeats with the ghosts before changing the snare. *Crooked Rent Day* uses beats 3 and 5 in 5/4. In *Clever Teacup*, counting step 7 in 6/8 includes a softer backbeat in bar 79 that a velocity cutoff missed.
- Check which drum hits an editor can reach. The brush accent control looks for GM 38 exactly on a subdivision. Even a one-tick offset can leave a whole passage unchanged. Keep the drummer’s timing and flag the missed hits.

## Listen in context

- Keep the peak and loudness checks separate. In 351 isolated checks, 342 peaks exceeded -60 dBFS but only 339 windows had measurable loudness. Organ keys 55, 63 and 87 cleared the peak check with no loudness reading. On 121, trombone key 73 at velocity 95 reached the meter floor. On 053, strings key 98 at velocity 67 did too. Check the same patch, articulation and controls before applying either finding to a different phrase.
- Check a swell at its opening and again near its peak. Seven organ probes fell below −60 dBFS in the first half second. On 006, 045 and 066 the first CC11 value of 0 or 1 arrived 1–2 ms after the attack. On 069 it arrived just before the attack. An empty controller history at note-on can hide the fade. Mark the later response unknown until measured.
- Repeat the same level-matched comparison. On *Back-Street Teacup*, the first guitar stroke gained 1.44 dB in one pass and 0.22 dB in the next. Both isolated keys responded, but the mix failed the 1 dB target on the repeat. The first pass also lost 7.65 dB of transient rise in that window. Keep the reference when the benefit fails to repeat.

- Check the DAW import as well as the MIDI. The funk importer skipped CC7. On *Back-Street Teacup*, applying the intended gain to the scratch track alone raised the median isolated mute peak by about 1 dB. Other parts can share its MIDI channel.
- A one-second peak can come from the next bar. For a suspect accent, find every attack in that window before changing its velocity. Solo the soft strokes to distinguish a silent key from a note masked by the band.
- Check each new pitch against the loaded patch. In *Dusty Tram*, MIDI 81 passed the vocal track’s written range but the measured response was effectively silent. Use the measured key list when ranking alternatives.

- Check the pitch jump and the gap where one instrument answers another. In *Dusty Tram*, two synth releases left only 17 ms before the voice. Shortening the tails and bringing the endpoints closer left 66–78 ms for the handoff.
- Match the patch levels when comparing registers. In *Dusty Tram*, the higher vocal answer peaked about 8 dB louder with identical velocities, timing and controllers. Compare several phrase windows before adjusting the fader.
- Check the contour across an octave edit. A rising half step can become a downward leap. Solo the rendered track at the change because a double can hide a missing note.
- Check each chord tone against the loaded patch. On lane 15 of the current funk kit, an isolated MIDI 36 sounded while chords entirely below 36 fell silent. Listen for missing bottom notes even when the upper voices register on the meter.
- Time semitone overlaps between parts. In *Lazy Sidewalk*, two passing notes traded places and the strings rubbed against the pad for a full second. Restoring their order cleared the clash after the key change.
- Shorten a held chord before moving a horn reply. In *Call From the Far Shore*, a shorter organ tail cleared space for the trombone. When horns copy strings, shorten the horn release on the receiving lane.
- When one keyboard plays the hook and the chords, move just the backing pattern first. Moving the whole lane pushed the hook too high in *Warm Shoeshine*. Check the bass for new overlaps.
- Play just the top notes of the backing chords into the next phrase. In *Early Postcard*, alternating G and A over the bridge chords echoed the piano answer without changing the hook.
- To lift a repeated string chord without pushing the melody higher, move the lower voices alone. In *Silver Teacup*, A3 and C4 rise an octave while D5 stays on top.
- Check whether the chart uses `KIT` or separate kick, snare, hat and cymbal patterns. A delay on `KIT` misses split lanes. Verify written kick and bass unisons separately from anticipations.
- Read back velocities through each fade. A quiet scratch pattern and a section fade can combine to bury the ghost strokes. Trace silent drums through Kontakt and the drum bus after the intro.
- Check the REAPER fader and the first automation point together. Creating a volume envelope can transfer the trim into that point. Match loudness before comparing renders.

## Keep the hook

- Find the hook's ceiling before rewriting the lead. Every hook and every answer keeps its exact intervals, so its leaps stay. Count them, let every other move become a step, and recompute the best chart. In *Patient Hallway*, 19 hook statements fixed 115 leaps, so stepwise movement could reach at most 0.375 and the chart at most 85.83. In *Dusty Ferris Wheel*, 69 of 127 fixed moves were leaps, which capped the chart at about 87.7.
- Count how much of the tune changed before trusting a score above 90. *Dusty Ferris Wheel* reached 90.03 only after 63% of its lead pitches changed. The hook's F#–G#–E became F#–G#–F#, and the sax stopped doubling the trumpet in the vamps. That version was rejected. Within the hook rule the best was 85.10, with 20% of the lead changed, all in the solos.
- Rework the free phrases first. In *Patient Hallway*, re-pitching only the bridge counter-line to steps (D E F E D / E F G F D) kept its contour, repetition and octave doublings. It gained 0.77 chart points and changed 4% of the lead.
- Move a backing note by a semitone only when it lands in the key and against the chord. In *Dusty Ferris Wheel*, 120 backing notes moved into C# dorian, none of them creating a new semitone, major seventh or minor ninth against an overlapping note. Unisons with the lead were left alone. The chart gained 0.49.
- Check a bass or pocket riff before cleaning its scale. In *Patient Hallway*, a synth-bass scale fix gained 0.36 but changed notes inside the pocket riff, so it was withdrawn.
- Check the range gate before moving a pad an octave. Raising the pad in *Dusty Ferris Wheel* put the brass outside 34–84 and failed the hard gate.
- Don't build on an earlier private take until it matches the installed song. None of the 14 earlier study takes started from the installed V2 source. The 86.03 take of *Patient Hallway* kept every attack but re-pitched the hook answers, so it couldn't be a parent.

- Read the hook comments before freeing any lead note. In *Call From the Far Shore*, every trumpet phrase is a call, an inverted call or a reply, so a 12-note lead change worth 1.46 points had to be discarded. In *Lazy Fire Escape*, *Lazy Sidewalk* and *Hollow Teacup*, the hooks and answers cover the whole lead. With every other measure perfect, those titles top out near 83–84.
- Lock the whole hook, not just its first note. In *Sticky Pinball*, protecting only the hook heads gained 4.00 points from the lead but rewrote the hook. Protecting every call and answer left 11 free notes and 1.57 points.
- Treat a repeating comp figure as a riff. The electric-piano comp in *Sticky Pinball* plays the same top notes in every groove bar, so re-pitching it in 15 bars was withdrawn. Check any figure that repeats more than four times before freeing it.
- Count the MIDI measurements after every octave move, not only the gate. Moving the effects lane up two octaves raised role separation in *Call From the Far Shore*, *Rooftop Pinball* and *Lazy Fire Escape*, but dropped 15 MIDI measurements. The same lane moved down kept them all, so try downward moves first.
- Check the range table before an octave move. Scratch guitar up an octave in *Rooftop Pinball* and the synth pad in *Rooftop Lantern* both crossed the brass or guitar limit and failed the gate. On *Call From the Far Shore* the chord-chop guitar reached F6, one key past the guitar's E6.
- Recount doublings after an octave move. Two octaves on the electric piano in *Lazy Sidewalk* turned two octave doublings with the lead into unisons. One octave kept them, for 0.11 points less.
- Leave a lane's lowest note alone. A semitone on the bass in *Call From the Far Shore* changed the detected tuning from drop C# to drop D, and the remaining C#1 then failed the range gate.
- Measure role separation from the exported tracks, not the chart lanes. The trumpet lane in *Lazy Sidewalk* also exports a hidden alto sax layer. Lane medians gave 0.817 against the reader's 0.789.
- Try both neighbouring notes for a single passing note. Raising the effects pickup a semitone cost role separation in *Lazy Fire Escape* and *Lazy Sidewalk*. Lowering it gained 0.10 and 0.03.
- Weigh a scale fix against role separation. Moving the effects C2 to C#2 in *Rooftop Pinball* gained 0.09 for scale but lost 0.11 for role.
- Raising the loudest notes to 127 is the only velocity gain that needs no proof. It added 0.85 on *Call From the Far Shore*, 0.42 on *Silver Mailbox* and 1.09 on *Paper Vending Machine*. The rest of the range needs soft guitar or clavinet notes near velocity 9, and each of those must be proved audible first.
- Count the 95th percentile over the MIDI reader's pitched notes. In *Lazy Sidewalk*, raising the top 91 chart notes left the percentile at 123, because the export adds a sax layer and two string notes.
- Extract with `--boundary-policy preserve` when a note straddles a section boundary. In *Call From the Far Shore*, a trumpet note across Full 2 and the coda made the default extract refuse both sections. The lead then counted 61 moves instead of 94.
- After each chart write, extract the current version again before the next write. A second write that still carried the original's digest failed as stale.
- List every edit in a cumulative experiment plan, including notes that return to the original. The first plan for *Rooftop Pinball* listed 60 of 64 edits and built a different MIDI file. Compare the experiment's take with the direct build byte for byte.

## Timing nudges and the role cap

- **Nudges pay in one direction only.** Rhythm counts meter coherence plus twice syncopation over every note in the song. Moving a note that sits exactly on the grid a tick off it, within its slot, adds 0.3–0.8 divided by the note count. Decision 114 allows shifts in either direction up to 15 ms; we moved later. Snapping a note onto the grid costs the same amount. One tick is enough, because the gain doesn't depend on the size of the shift.
- **The gain can be computed exactly before any build.** On *Cheap Weathervane* the rhythm emulator predicted a gain of 0.2586 points, and the built step scored exactly that.
- **Move every note that shares an onset as one group, in one direction.** Chords, layers, unisons and kick-bass meetings move together. On *Cheap Weathervane* this cost only 0.06 of ceiling and kept every doubling and the bass-kick timing exact.
- **Lock by what the header says, not by pattern names.** The last hook return in *Painted Mailbox* and the coda quote in *Cheap Weathervane* had pattern names that didn't say "hook". Locking them moved both titles further from 90.
- **Check the hook's own leaps first.** The hook in *Borrowed Window Box* has two tritone leaps, and its three exact copies alone lock more leaps than the title can afford. Nothing around it can open the title.
- **Compute the role-separation cap before trusting a paper ceiling.** *Cheap Weathervane* opened at 90.21 on paper, but compliant octave moves reach role 0.70 only, which alone costs 2.3 points. *Painted Mailbox* stops at about 0.76. Under the hook rule, a ceiling under about 90.15 is effectively closed unless role is already near 1.
- **Compare chart-extract with the MIDI before editing a lane.** In *Painted Mailbox*, one bass note crossing a section boundary was missing from the extract. chart-write then refused every edit in that bass section, even one-tick nudges.
- **Split big experiment choices.** `midigenesis experiment` refuses a choice with more than 512 edits. A whole-lane octave move of a busy lane needs one choice per lane.

- **Codex's seven crossings are not routes under today's rules.** Codex's own audit (steer/codex, "Codex Music A/B answers") shows each one re-pitched lead or hook notes: all 26 hook tops in *Dusty Tram*, 31 of 50 in *Back-Street Teacup*. Each also moved part medians by 10–26 semitones, dropped velocity floors on every title and shifted thousands of starts. *Hinge and Pivot*'s last edge was bass timing alone, and *Round Transit*'s was releases alone. *Porch Light Arithmetic* added no electric-piano notes: its 257 attacks stayed, and 201 of them moved in time. Morph and Morph50 settings gave +0.001 to +0.017 each, with no crossing in 7,259 settings.

## Make the quiet notes count

- Widen the velocity range from both ends. On the 34 titles needing the smallest range, the 95th percentile sat within six units of the required span. Lowering the soft notes alone could never reach it, so the loud end has to rise too.
- Find which players carry the quietest 5%. On those 34 titles, nearly all the drops fell on scratch guitar, chord-chop guitar and clavinet, at velocity 1–10. Each instrument key needs its own audibility proof before the gain counts. The rule is: from the attack to the end of the note or 3 seconds, whichever comes first, the peak is above −60 dBFS, the loudest momentary reading is at least −55 LUFS, and at least three readings are above −60 LUFS.
- Check what the calibration actually sampled. The isolated checks used the note nearest velocity 88, so none fell at velocity 20 or below, and the trumpet was never probed. A half-second window missed organ swells whose CC11 rose 243–289 ms after the attack, and its loudness reading fell under the −70 LUFS gate even when the peak was clear.

## Keep the band's sound when chasing the score

- Keep every part near its own register. Moving a whole part an octave or more raised the separation score but made the renders sound wrong, with short high notes heard as beeping. Each pitched part now stays within 7 semitones of the original's lowest and highest note, and its middle note within 7 of the original's. Under that rule 33 of 38 earlier passing versions failed.
- Re-voice upper parts only onto other notes of the chord sounding at that moment, at most 30% of a part's notes. Shifting a whole part up the scale keeps it in key but changes the harmony.
- Leave the bass alone. The bass and whatever part is lowest at each moment keep the original's note names. Only an off-key note may move, by one or two semitones into the key. Keep every part above MIDI 28, and keep chord parts' middle notes more than 5 semitones above the bass's.
- Do not turn chops and stabs into held notes. Lengthening notes raised the score, but stretching clavinet, chord-chop guitar and horn notes to 2-6 times their original total length changes the groove. No part's total held length may exceed 1.25 times the original's, and chop and stab parts are not lengthened.
- Under these rules, how clearly the instruments occupy separate registers is what keeps most songs below 90. Rewriting the lead inside its own range, plus careful re-voicing, took eight songs over 90. The other near-misses landed between 87.3 and 89.98.
- A note shortened below a part's original shortest length needs its own audibility test before it counts. One percussion hit tested at 480 ticks took a song from 89.97 to 90.002.

## Charts from the song factory (December 2026)

From logs, charts and MIDI, not from listening.

### Hold a bend with a second BEND line
A bend drops back to 0 about a quarter step after its last step, even under a ringing note. In 114 of 1,599 songs this happened in 252 places; in 159 places in 74 charts the writer meant a hold (`BEND 10 0 > 1 2`, then `BEND 14 1 > 0 1`, with 0 in between). Most: b3077, e54, t11, industrial 124. To hold, add a second line such as `BEND 13 -2 > -2 4`. Check that a bend's reset lands before the next note too: b2050 was held for one late reset.

### Put BEND, DIP, SWELL and CC directly above the note line they shape
Below the last note line of a pattern they are never played. In research's example `PAT replies GTR`, `BEND 11 0 > -1 6` sat below the last note line and never sounded; moved above `G .... .... ..O- ----` it does. The fault list counts 20 swells written below their notes. Read the MIDI back for a controller event in that bar.

### `over` replaces the notes, not the old pattern's controllers
Bends, swells and controllers of the replaced pattern stay in that bar. In electronic 008 the closing fade of "Last drop C" bar 8 was broken up by an `over`; w510 cell 4 "Verse 1" bar 8 has the same. Check the controller events of every bar an `over` touches.

### A LAYER copy carries the notes, not the controller lines
The copy has the notes and their marks, not the BEND, SWELL, CC or PUMP lines of the source; write them on the receiving lane. A LAYER is also skipped in a section where its lane has notes of its own (f200 funk cells 042, 049, 053, 055; w1687 cell 1). Count the receiving lane's attacks per section.

### Mark a planned silence and keep it to 4 seconds
Everything silent for more than 2 seconds holds the song unless a `#` line names it with gap, hole, stop, rest, break or silence, and it lasts 4 seconds or less. This held 19 of 35 held songs. b4002, b4055, b4060 and b4070 (piano) had 2-6 second pauses with no such line.

### Read the idea before changing a held silence
b2053 "Jellyfish Traffic Lights" writes `mute ALL` in each section named "Red", so its 4-second pauses are meant; the check does not count `mute ALL` as a written stop. Four such songs were filed unchanged by hand as b4502, b2553, b4555, b4570; b4560 kept its pauses too, but its vibes above F6 were moved down an octave. Repair on a numbered copy (b?5NN) and leave the first result held.

### Check vibes, EP, organ and strings against their written ranges
VIBES F3 to F6, EP E1 to E7, ORGAN C1 to C7, STRINGS E1 to E7. More than 8 notes and 10% outside the range hold the song. b4016, b4054, b4063 and b4075 had 12 to 29 vibes notes above F6; moving that line down one octave put every note in range (copies b4516, b4554, b4563, b4575). Trick Candle (b4560) later had its highest vibes notes moved down too. 17 finished new-style songs still have one to six such notes.

### Check top keys against what the kit renders, not the range table
In kit-funk5-R1 chord chops (lane 11) sound up to 81 and are silent at 82-83; lead guitar (lane 12) is silent at 83 and 88; vibes (lane 26) sound to 88-89 and are silent at 90 and 92. The range files still list 44-92 and 53-90. b4028 had 3 of 12 vibes seconds silent (keys 90, 92); b3011 had 7 of 76 chops at 82. b3013, b3038, b4049 (vibes 90-93) and b4022 (chops 83-86) passed only under the 5% allowance. Fix: move those notes down an octave.

### Check the instrument range after widening a register
The ±7 semitone register rule (decision 147) can still cross an instrument's limit. The newer judge would hold 27 of the 200 v3 funk songs for notes out of range, mostly trumpet above 84 and clavinet below its range (005, 008, 012, 017 ...). Compare every moved part with the range table as well as with the original.

### `mute KIT` silences all seven drum tracks
It mutes PERC and CONGA too. In 1999 bar 44, 2048 bars 48 and 60, and 2123 bar 52 the shaker and congas stopped with the kit. Name the drum tracks to mute instead. In industrial, `over` with a KIT pattern also silences MACH.

### `mute` takes lane names, not drum names
b2014 says `mute kick` on lines 401, 435 and 483; no part has that name, so the kick plays on. Write lane names with spaces between, or ALL, and check that the muted lane has no attacks in those bars.

### Count the steps in every drum row
Drum rows fill whole bars, like G, M, S and A lines. b2059 line 155 is 33 steps instead of 32 (fix: last rest 5 to 4; the MIDI came out identical, so no new render). Industrial 246 line 508 had one kick step too many. 14 industrial songs exported no MIDI until their short drum rows were ended with dots.

### Start the chart with `CHART 3`
Without it, `'` on G lines and carried-on loudness do nothing: 100 of 319 funk songs used `'` for nothing. With it, lengths or loudness changed in 112 of 321 funk songs and starts and pitches in none. `!` and `'` do nothing on N lines; write loudness and length there.

### In industrial grids, only O rings on with a dash
X and x are always short, and `-` after them is silence. 73 of 125 industrial songs wrote dashes after chugs; in 314 and 319 those dashes do nothing. Use O where the chug should ring.

### Vary a chorus before 15 equal bars
b2018, b2068 and b2070 were held for 15 or 16 equal chorus bars in a row. Change at least one bar inside every run of repeated chorus bars.

### Find the velocity behind a "far too loud" stop before cutting swells
The electronic render stops when a lane above 8 peaks over -4 dB, then retries with CC1/7/11 cut to 1/2 and 1/4. b2085's dark pad stayed at -3 and -4 dB on every pass: one 4-note chord at 138.2 s has velocity 98-103 against a track median of 75. b1048's 53 pad notes are at 97-103 (b1001's pad: 61-77); cutting swells took it from 8 to 2 to -1 dB only. Lower the loud chord's velocity in a copy. On Massive X the mod wheel adds about 20 dB.
