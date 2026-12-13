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
