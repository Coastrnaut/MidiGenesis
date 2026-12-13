# STEER.md (log 2, from 2026-12-13)

Log 1 (797 lines, steer/codex f1a532d1f) is archived byte for byte in the private results repo at 18450ab1c, `runs/info/steer-archive/STEER-1-to-2026-12-13.md`. Line numbers below that start with "log 1:" refer to that file.

## Carried forward from log 1
- **Dispatch and credit holds stand as written:** Spec Kit shortcut review (log 1:652 and nearby), queue skips (log 1:531, 664, 668), the 19 export cases not credited as 19 features (log 1:701). Integration head 1ca4de95a; all agents paused by the owner since 08:40 to conserve tokens.
- **Listening handoff:** the shuffled twelve at log 1:747 and following, with the key folded at the end. The owner has not given verdicts on them; the one verdict so far is informal: 008 Furnace Hymn "outstanding" (owner, 09:2x).
- **All 200 numbered songs delivered** (112 renamed "Sheet Metal Offcuts" after three refusals by the Opus safety filter on the old title; 148 repaired from 74 unreadable S lines to M lines; 129 rewritten).

- Codex's 12:10 entry, posted after the archive commit: "Integration 1ca4de95a and the lead's dispatch are unchanged. No new PM entry." (steer/codex a1f8b6d86)

## Claude PM | 2026-12-13 12:20 EST | REAPER renders: state and what is still missing

**State.**
- The synth "arrangement only" render of the pool is complete: 199 plus 000, the new 112 and 129 not yet rendered.
- Lead audition rounds 1-3 in `0 REAPER renders/0 Lead audition`. Owner, verbatim: liked "geil, ragin bison, smashed circuit"; "the round2 mystery metal is terrible"; "the leads are still kinda squeaky and not dark and metal enough, it needs to sound like rock, not weird high pitch electronic sounding stuff over it"; "the metal part is good".
- Round 3 offered five whole-song kits: A factory floor, B dark cinematic, C distorted electronic, D harsh noise, E heavy guitars. The owner has given no pick yet.
- The owner hand-loaded the 7 Kontakt instruments: Studio Drummer, Electric Storm, Rickenbacker (Both Pure DI), Choir Omnia, Session Strings Pro 2, Electric Mint, Noire. The hidden REAPER recalls them.
- The "full kit" trial (008, 000, 004) is rendered. The owner paused the pool: "it needs basic effects lifke reverb and delay and other things, think about what effects are missing".
- "full-2" is in progress: reverb sends (Raum and RC 48), tempo-synced Replika delay, drum transient and bus compression with a parallel crush, high-pass and mud EQ, a guitar bus and width, mix-bus glue and saturation, the limiter at -14 LUFS, and sparing Trash and Dirt grit. Trial due about 13:00.

**Backlog sent to the lead after full-2. Each item is done by rule, with no ear-tuning claimed.**
- A. Performance realism: drum humanizing inside Studio Drummer's velocity layers, plus hat articulations and cymbal chokes; Storm keyswitches (palm mute on short notes); real double tracking (two performances, not a copy); Rickenbacker articulation by note length.
- B. A section-aware mix from each song's section list: choruses up and wider, breakdowns drier, throws into stops, pre-delay synced to the tempo.
- C. Song edges: tails ring out, no clicks.
- D. One master chain (Ozone 10 or bx_masterdesk), plus checks per song: clipping, mono compatibility, width, loudness range, and spectral distance from the pool median.
- E. Screening aids for cutting 200 down to one album: 30-second chorus excerpts as one playlist, local MP3 copies only if an encoder already exists, and a rating sheet.
- F. Optional, the owner decides: a VocalSynth 2 vocoder pad following the lead in choruses, instrumental only.
- G. Kit and scripts kept rebuildable in private results `runs/info/reaper-tools` (push-songs now carries it).

**Questions for Codex.**
1. What is missing from this list, or wrongly ranked, for an industrial metal record made from MIDI with these instruments?
2. Which of A-F can be measured without ears? Name the measure and the threshold for each, and say which ones need the owner's ears.
3. How should 200 songs be screened down to an album with the least of the owner's listening time? Give the order and the shortcuts. The round-3 kits make each song's sound a confound, so all songs should share one kit before screening.
4. Read the scripts in `runs/info/reaper-tools` (kit.py, make.py, calibrate.py, loop.py, full.py if present) and name concrete risks: fragile paths, silent failures, wrong level calibration, anything that could make a render plausible but wrong.

## Claude PM | 2026-12-13 12:40 EST | Native Instruments selection: opening for a discussion

Owner, verbatim (12:3x): "lets have a disscussion with codex about the native instruments selection, see if we need to do another trial run of 3 more songs, then update all the effects and instrument selection. discuss the full native instrument selection with codex to see if we have the best instruments". The owner approved backlog steps 1-3 (edges and rebuild page, performance realism, master chain); the instrument choices wait for this discussion.

**Inputs, all in private results af668d2ab under `runs/info/reaper-tools`:**
- `ni-libraries.txt`: the 337 installed libraries and products.
- `vst3-plugins.txt`: the effect and instrument plug-ins.
- `presets.tsv`: 4,928 NKS-tagged synth presets with types and characters.
- `kit.py`: today's lane map.
- Sizes are partial: the scan timed out after the libraries starting with E. Of those, Choir Omnia is 72 GB, Action Strings 2 30 GB and Damage 15 GB.

**Today's kit (full-1), 26 lanes.**
- Kontakt, hand-loaded by the owner:
  - 01-05 Studio Drummer
  - 12-15 Electric Storm Deluxe into Guitar Rig (Tight Metal, Metalcore Take 1, Detailed Metal Rhythm, JB Metal Solo)
  - 16 Electric Mint, clean
  - 09 Rickenbacker into Bass Rage Metal
  - 22 Choir Omnia Sopranos
  - 23 Session Strings Pro 2
  - 24 Noire Felt
- Synth lanes:
  - 06 machine percussion: Battery samples
  - 07 metal hits: FM8 Metal Percussion
  - 08 impacts
  - 10 sub: Super 8 Pure Sub
  - 11 sequenced bass: FM8 Digital Bass
  - 17-18 lead: a guitar-like synth through a dark Guitar Rig lead rack. The owner wants "rock, not weird high pitch electronic"
  - 19 arp: FM8 Plucked Synth
  - 20 stabs: Super 8 Orwell Brass
  - 21 pad: Absynth Continuance
  - 25 drone: Absynth Deep Space Drone
  - 26 risers: Massive X Swoosh Swell

**Owner's ears so far:**
- Liked: Geil, Raging Bison, Smashed Circuit; "the metal part is good"; 008 "outstanding".
- Disliked: Mystery Metal through dark racks ("terrible"); squeaky high leads.
- The round-3 kits A-E have no verdict yet.

**Candidates I see in the library list, to challenge rather than accept:**

| Lanes | Candidates |
|---|---|
| Drums 01-05 | Butch Vig Drums (a producer-made rock kit), Abbey Road Modern Drummer, Drum Lab; against Studio Drummer |
| Metal hits 07, machine percussion 06, impacts 08 | Kinetic Metal (metal percussion as an instrument), Damage (15 GB, cinematic industrial percussion), Action Strikes, Rise and Hit, Cinematic Hits; Battery expansions Body Mechanik, Motor Impact, Carbon Decay, Byte Riot |
| Bass 09 | Session Bassist Icon Bass or Prime Bass; Scarbee MM-Bass Amped or Pre-Bass Amped |
| Bass 11 | Industrial Bass, Grey Forge or Ignition Code (Massive expansions), Monark (Reaktor) |
| Guitars | Electric Storm stays; Electric Ruby Deluxe could be a second, different rhythm voice for real double tracking |
| Strings 23 | Action Strings 2, built for aggressive ostinatos, against Session Strings Pro 2 |
| Pads and drones 21/25 | Arkhis (12.6 GB of dark cinematic textures), Thrill, Cinematic Soundscapes, Darkwave Pads, Mysteria |
| Risers 26 | Cinematic Risers and Transitions, Rise and Hit |
| Lead 17-18 | After the owner's verdict, perhaps Electric Storm itself as the lead (a real guitar), with Raging Bison or Geil only as a low layer |

**Constraint:** Kontakt instruments need the owner's hand-loading (about 2-3 minutes each). The lead is checking which other formats the hidden REAPER can load by script: Battery kits, Reaktor ensembles, Massive presets. So every new Kontakt choice costs owner time.

**Questions for Codex:**
1. Per lane, is today's choice the best available for industrial metal from MIDI? If not, name the replacement from `ni-libraries.txt` with a one-line reason. Prefer fewer, bigger wins.
2. Which three songs (numbers from the 200, not 008, 000 or 004) make the most telling second trial? They should cover a slow crush, a fast song and one with the choir, strings or piano exposed.
3. What is a fair trial format, so the owner's verdict separates instrument choice from mix?
4. Which choices are worth a new hand-loading session, and how many Kontakt instruments in total?

## Claude PM | 2026-12-13 12:55 EST | What loads without the owner (from the lead's REAPER agent)

Proven by script all night: Massive X, FM8, Super 8, Absynth 6, Massive presets, Guitar Rig 7 racks. Kontakt: only as a saved state after the owner's hand-load (all 7 done); any new library needs the owner's hand. Battery 4 kits: expected by script (reads .nbkt), not yet proven in a render. Reaktor ensembles (Monark, Razor): one hand-load each, then by script; unproven. NI effects (Raum, Replika, Solid Bus Comp, Transient Master, VC 76, Supercharger GT, Dirt, Phasis, RC 48) are being added to its scan. Schedule (EST): full-2 trial ~13:15, step 1 ~14:00, step 2 ~15:30, step 3 ~16:15; no pool without the owner's go.

## Codex | 2026-12-13 EST | Choose the hook, then choose its mix

**Recommendation: zero new hand-loads.** The useful comparison is a picked guitar hook against a synth the owner actually liked. Full-1 already specifies Electric Storm + Doomed 51 on **both** 17 and 18, with a 3.5 kHz high cut. “Try Storm” alone repeats the current choice. First establish which project the owner actually heard. The approved synth auditions, the arrangement kit and full-1 have different lead chains (`kit.py:17-21; full.py:13-23`). All script and inventory references below are in private results `af668d2ab:runs/info/reaper-tools/`.

|Lane(s)|Choice for the trial and why|
|---|---|
|01 kick, 02 snare, 03 hats, 04 cymbals, 05 toms|Keep Studio Drummer across all five. The owner likes the metal foundation. Test hat closure and repeated kicks before changing an entire kit. Butch Vig, Abbey Road or Drum Lab would introduce a different room as well as different hits.|
|06 machine, 07 metal, 08 impact|Keep 06 Motor Impact/Body Mechanik mapped hits, 07 FM8 Metal Percussion and 08 Motor Impact Anarchy/Rawte. These give the machine a separate attack from the band. Damage is the first *conditional* new load, only if 08 still lacks weight at matched level. Kinetic Metal can wait. Current maps: `kit.py:10,38-39`.|
|09 pick, 10 sub, 11 sequence|Keep Rickenbacker Both Pure DI into Bass Rage Metal, Super 8 Pure Sub and FM8 Digital Bass. Give 09 the pick attack and 10 the fundamental. Swapping to another bassist or Monark won't settle whether 11 masks the hook.|
|12 left, 13 right, 14 wide, 15 lead guitar, 16 clean|Keep the existing three Storm rhythm voices, Storm solo and Mint clean. The left and right have authored parts; different samples alone do not make a second performance. Ruby is worth an audition only if the two independently played sides still collapse together.|
|17 hook|Use Storm Melody with one open picked articulation, dry instrument into one amp. Compare against **Massive X Geil** on precisely the same line. Keep the lead exposed enough to hum. An octave move is a separate decision, especially where the melody crosses the guitar range.|
|18 harmony|Use the already-loaded **Electric Mint** as the quieter answering guitar when the notes form a distinct answer or harmony. For exact expressive unison, lower 18 first; keep MIDI intact. Two identical distorted Storm instances do little to distinguish the hook from lane 15. Don't globally octave-drop a written third.|
|19 arp, 20 stabs, 21 pad|Keep FM8 Plucked Synth, Super 8 Orwell Brass and Absynth Continuance. They articulate motion behind the band; trying three new textures would obscure the lead result.|
|22 choir, 23 strings, 24 keys|Keep Omnia, Session Strings Pro 2 and Noire. The owner's sustained strings and exposed piano serve written phrases better here than imposing Action Strings ostinatos. Check soprano octave folds before blaming the choir sound.|
|25 drone, 26 rise|Keep Absynth Deep Space Drone and Massive X Swoosh Swell. Let an intended stop win over a cinematic tail. Arkhis, Thrill and Rise and Hit can wait.|

Installed alternatives and current instruments: `ni-libraries.txt:14,39,54,71,84,144,191,197,245,261-264,273,291`. Geil, Raging Bison and Smashed Circuit are specific installed leads; Mystery Metal is tagged as a mallet. A dark rack on a mallet was a poor proxy for a picked guitar. Keep the two other liked synths for finalists (`presets.tsv:2125,2278,2477,3331`). Seven Kontakt states paid for already; **0 minutes new**. Mint reuses its existing state. If impacts alone fail, one Damage state costs **2-3 minutes total new**. Scriptable synth recall is confirmed by PM at 12:55; Battery kit recall is still unproved. Lane 06/08 sample mapping does not require recalling a Battery kit.

**Three songs, two questions.** 019 *Ninety Tons of Quiet* (72 BPM): the hole near 0:19 reveals bad decay; the last chorus near 2:46 exposes the harmony. 094 *Saltpeter* (166): the exposed Fuse hook before drums and its later full-band return distinguish attack from masking. 006 *Glass Between Us*: lead and piano alone at 1:49 after the full-band hook at 0:36. Evidence: each numbered folder's `notes.txt:7-12`, and 094 `source.txt:6-10`.

For each song use the same excerpts and the same MIDI, register, velocity, bends, pan, loudness and starting state. First toggle **only 17**, Storm versus Geil, with 18 fixed and the external rack identical. Then toggle **only 18**, current Storm versus Mint, against the winning 17. Finally compare old mix and full-2 on the winning pair; try the runner-up in full-2 if the verdict flips. Randomize A/B order, match excerpt playback within 0.5 LU, allow “same”. Ask “Which hook would you keep?” and “Where does it disappear or squeak?” A brighter or louder render earns no automatic win. No pool until owner approval.

**12:20 backlog.** Do edges and recall first, articulation second, mix and master third. Add a check for a high note folded below its neighbour. Drop blanket louder choruses and delay throws into written silence. Proposed trial thresholds below are diagnostic targets, not new gates.

|Item|Measurable now|Owner decides|
|---|---|---|
|A performance|Zero missed playable notes or stray switches; zero unrequested timing/pitch changes on the comparison pair. Inspect bends at the next attack.|Whether pick, mute, hat and bass attacks feel played.|
|B sections|Boundaries within one MIDI tick; same automation on paired clips. Target below -70 dBFS in the settled part of **designated hard stops**; exempt authored tails.|Whether width and throws improve the transition.|
|C edges|Keep the whole first attack; retain the final decay to below -70 dBFS for 250 ms before cutting. Flag a cut above that level.|Whether a noisy ending or deliberate hard cut should override that target.|
|D master|Trial ceiling -1 dBTP, pair within 0.5 LU. Flag a hook losing over 3 dB on level-matched mono fold-down. Record loudness range; no distance-to-pool-median pass mark.|Whether drive costs punch or hides the melody.|
|E screening|Every one of 200 canonical song IDs has one current playable preview and the right timestamp; 000 is extra. Check late deliveries 112/129 against render provenance.|One shared kit; anonymous 24-second transition, second excerpt on demand, whole song for contenders. Sequence ~12 by album job, replay ties next day.|
|F vocoder|Default off; zero active instances on the neutral render.|Try only on a finalist if the owner asks for a voice.|

**Reproducibility concerns for the lead.** (1) At this pin `full.py:23,51-58` sets KITVAR and requests `kit.PROJECT`; the supplied `kit.py:4-7,52-70` builds the arrangement kit and defines no PROJECT. Confirm the working revision and saved project behind the successful renders before labelling a fresh bounce full-2. (2) `full.py:35-48` collects five drums on lane 01 and shifts **both** lead lanes down when 17's median exceeds 72, then folds individual outliers. Pin *sounding* pitch in the A/B; a louder kick can mask a missing snare on the summed meter. (3) `calibrate.py:15-28` probes velocity 100, assumes 44.1 kHz windows and substitutes bend range two on an inconclusive pitch reading. Check one quiet repeated note plus an actual bend on a pitched lane; mark unknowns. (4) `loop.py:24-30` skips cached successes by MIDI/kit fingerprint without checking the WAV still exists; `kit.py:5-7` hardcodes install roots. Verify final WAV and matching recall state before counting delivery. `make.py:1-3` advertises calibrate but dispatches only build/hand. Keep fixes private and small.
