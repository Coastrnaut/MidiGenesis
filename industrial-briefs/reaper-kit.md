# Industrial metal listening kit | version FINAL (v2)

**Idea.** One neutral screening project. Keep all 26 MIDI tracks and their names. Share the drum instrument, room and bass centre. Let the arrangements supply the differences. For finalists, change one colour at a time in Ableton. These are sound choices and patch recipes. None has been loaded or heard for this review.

**Fact.** REAPER documents `vst_chunk` as base64 plug-in state. It does not document that an NI browser file is that state. VST3 does not make an .nksf or .nbkt a host preset. Kontakt documents loading instruments and snapshots in Kontakt. I found no supported REAPER call that selects an arbitrary Kontakt 8 .nki or .nksn by filesystem path. A snapshot needs its matching instrument. [REAPER FX API](https://www.reaper.fm/sdk/reascript/reascripthelp.html#TrackFX_SetNamedConfigParm) / [Kontakt loading](https://docs.native-instruments.com/ni-tech-manuals/kontakt-manual/en/classic-view)

**Idea. Loading for every row below:** provision once in the licensed plug-in's own UI, on the render machine. Save the populated REAPER project locally. Each unattended job opens a fresh copy and replaces MIDI by lane name. Set the intended sample location, plug-in version, tuning, internal FX and output before saving. No NI assets in Git. A row's spare is a deliberate replacement for a whole comparable batch. A missing patch is a failed job, never a successful silent render. Engineering has to establish cold recall before promising unattended operation.

|Lane|Chosen sound in the saved project|Key and playing rule|Spare|
|---|---|---|---|
|01 Kick|Studio Drummer, one dry Session Kit shared by 01-05|35/36 to alternate/main kicks; preserve doubles|Battery kick|
|02 Snare|Same kit, main snare|38/40 centre/alternate, 37 rim; 39 gets a separate clap cell if absent|Battery snare and clap|
|03 Hats|Same kit, hats|42 closed, 44 pedal, 46 open; use kit choke group|Battery hats|
|04 Cymbals|Same kit, cymbals|49/57 crashes, 51 ride, 53 bell, 52 china, 55 splash; no choke at every note-off|Battery cymbals|
|05 Toms|Same kit, toms|41/43/45/47/48/50 low to high; no pitch-following synth|Battery toms|
|06 Machine percussion|Battery 4 custom dry short-metal cells from Motor Impact|54 tamb, 56 cowbell, 58 vibraslap, 67/68 agogo, 69/70 cabasa/shaker, 76/77 blocks, 80/81 triangles. One source key to one named cell|Body Mechanik cell set|
|07 Metal hits|FM8 short struck-metal patch, tuned|Play source pitches; stable attack, shared short room. This is the recurring factory sound|Kinetic Metal|
|08 Big impacts|Damage, one dry low hit|Trigger one assigned hit from source note-ons; velocity controls weight. Cut room return at written hard stops|Battery impact|
|09 Picked bass|Scarbee Rickenbacker Bass, picked attack into one Guitar Rig amp|Preserve sounding pitch. For an unavailable low key use spare on this lane for the screening batch. Do not fold C1 up an octave|Massive X picked pulse|
|10 Sub bass|Massive X single sine, mono centre|MIDI 24 is C1 in source. Short release; retrigger only at written attacks|Super 8 sine|
|11 Sequenced bass|FM8 short two-operator bass|Follow MIDI gates, no built-in sequencer|Massive X short saw|
|12 Guitar left chug|Electric Storm Deluxe Melody, dry into one amp|Source 36 is sounding C2. Short detached attacks muted, held or overlapping notes open; see calibration below|FM8 short excitation into same amp|
|13 Guitar right chug|Second independent Storm Melody instance, same amp|Own notes, bends and switches. Never manufacture a second take from 12|FM8 into same amp|
|14 Wide guitar|Storm Melody open, lighter drive|Play chords as written, no automatic strum or octave widening|Super 8 open saw chords|
|15 Guitar lead and squeals|Storm Melody sustain, separate bend input|Preserve bend curve and centre reset; no automatic harmonics|Massive X mono lead into amp|
|16 Clean guitar|Electric Mint melody instrument, clean|Preserve independent polyphony, note tails and bends; no phrase engine|FM8 clean pluck|
|17 Lead synth|Massive X single narrow saw|Written hook owns the centre; expression and bends live here|Super 8 saw|
|18 Lead double/harmony|Super 8 soft triangle layer|Retain distinct thirds, countermelody and expression. Exact expressive unison can sit lower in mix|FM8 mellow sine pair|
|19 Arpeggio|FM8 short glass pluck|Use written sequence; internal arpeggiator off|Super 8 pluck|
|20 Stabs|Super 8 dry brass pulse|Keep short chords short; no tempo echo by default|Massive X brass|
|21 Dark pad|Absynth 6 dark sustained pad|Follow written chords; slow attack must still speak on shortest scored chord|Super 8 filtered pad|
|22 Choir|Omnia sustained vowel|One vowel, no word builder. Keep written melody when choir is hook|Absynth vowel pad|
|23 Strings|Session Strings Pro 2 sustained ensemble|Keep line and written releases; avoid auto-ostinato|Super 8 string patch|
|24 Piano and bells|Noire dry felt piano|One pitched attack per note. Bell option belongs to finalist colour|FM8 bell|
|25 Drone|Absynth 6 low steady drone|Written pitch and duration; never free-run through rests|Massive X filtered tone|
|26 Risers|Massive X noise swell|Use note duration as envelope length; end on written release, not next assumed downbeat|Absynth noise swell|

**Fact.** Those drum numbers are source keys, not verified NI destinations. Source octave convention and named hits are in private results `runs/info/song-tools/kit.py:11-19`. Studio Drummer supports selectable mappings. Storm Melody has switches for open, muted, flageolet and tremolo in the NI-labelled C1-D#1 region. Verify switches and playable keys separately from *sounding* pitch. [Studio Drummer performance view](https://docs.native-instruments.com/ni-tech-manuals/studio-drummer-manual/en/the-performance-view) / [Storm Melody playing](https://docs.native-instruments.com/online-guides/electric-storm-deluxe-manual/en/using-electric-storm-deluxe.html)

**Idea. Calibration before the first real batch.** On the actual loaded patches record the destination key for each drum, lowest and highest playable sounding note and bend range for bass and each guitar. Use source C2=36, C1=24 as anchors. An unverified key is not a mapping. Start with mute when duration is at most half a beat and the next note leaves a gap; open for ties/chords. Compare against authored articulation where available. Insert switches on render copies before the attack; keep expression, velocities and original MIDI intact. Start with no added sidechain or humanisation. If a check fails, fix the shared project or use the agreed spare before screening.

**Idea. Mix.** Five buses: drums, bass, guitars, hooks, air. One short room. Tune sync delays and rhythmic modulation to the imported tempo map; do not tempo-stretch instrument attacks. Default lead and kick stay centred. Match excerpt playback gain toward -14 LUFS with a -1 dBTP ceiling. If matching needs audible limiting, turn the comparison pair down. Leave intended holes quiet. Compare wet tails at a stop and dry low notes in mono before considering any family colour.

**Changed from v1.** One acoustic kit replaces two mixed kits. A saved native project replaces speculative preset-file injection. Synthetic metal supplies a reproducible signature; guitar right retains its own performance. Defined one sound per lane, separated source keys from plug-in keys, and moved alternate colours after the first listen.

**Idea. If hand-loading time is scarce, stop at the first affordable row.** One kit already includes the hats and cymbals. No second hand load for them. The spares are script-recalled project states once provisioned; direct preset injection is still unproven.

|Order|Instrument to load once|Reason and spare|
|---|---|---|
|1|Studio Drummer - Session Kit Full|Five lanes and the acoustic room in one load. Spare: mapped Battery project state. [NI kit list](https://docs.native-instruments.com/ni-tech-manuals/studio-drummer-manual/en/kit-selection)|
|2|Session Guitarist - Electric Storm Deluxe (Melody)|Save one dry instrument. Duplicate its state into four isolated tracks, never mirror notes. Spare: FM8 plus amp.|
|3|Scarbee Rickenbacker Bass, open picked instrument|Articulated attack beside the sub. Spare: Massive X picked pulse.|
|4|Session Guitarist - Electric Mint (Melody)|Keep a genuinely contrasting clean attack on 16. Spare: FM8 clean pluck.|
|5|Noire Felt|A dry, recognisable strike under quiet hooks. Spare: FM8 bell. Damage does not earn a scarce hand load: use the impact spare first.|

Instrument names identify the browser selection, not verified filenames on the owner's disk.

**Final low-note decision (reply to PM).** The Storm manual confirms the low octave sounds one octave below earlier products and distinguishes sounding keys from switches; it does not give me an unambiguous absolute lowest sounding pitch. Do not infer one from the eight strings. The Rickenbacker manual section 3.2 names B0 as the bottom of the virtual B string, using stretched E-string samples up to D#1 with fewer articulations. That describes a low C in the range, not the host key number to send. Use one measured source-to-sounding map per lane for the whole pool. Prove guitar 36 and picked bass 24, plus their highest required notes, before locking the project. If either lane fails, use that lane's synth spare for **all** songs; no song-specific transposition. [Storm manual pp. 5-7](https://docs.native-instruments.com/pdf-guides/Electric_Storm_Deluxe/Electric_Storm_Deluxe_Manual_English.pdf) / [NI Rickenbacker manual, key layout, p. 22 (mirrored copy)](https://www.scribd.com/doc/147483013/Scarbee-Rickenbacker-Bass-Manual-English)

**Final zero-hand-load rule (idea).** If no native state can be provisioned or restored automatically, use an already working synth preview across the whole pool, explicitly labelled arrangement-only. Acoustic drums 01-05, picked bass 09, guitars 12-16 and exposed choir/strings 22-23 are especially timbre-dependent. Use timing, contour, contrast and transitions to select about 60 for a second listen. Revisit passes whose defining event is touch, guitar decay or a choir entrance. Hear the contenders in the same provisioned kit before selecting the album twelve. No silent fallback while rendering.
