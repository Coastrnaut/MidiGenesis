# Album bible: "Lantern Hours" (pilot P0, 4-track instrumental EP)

Lab pilot, 2026-12-02. Written by the research session acting as the AI planner, following
[production-strategy.md](../production-strategy.md) section 4.1. Offline, no provider calls. Original concept and
material; no artist imitation, no copied songs.

## 1. Concept

One night at a coastal lighthouse, told in four watches: lighting the lamp at dusk, the long quiet hours, a squall
line passing over, and handing over at first light. Instrumental, synth-pop to downtempo, with a warm acoustic
closer. The beam (a rising call) and the tide (a falling, stepwise answer) are the two album motifs.

## 2. Tempo band and keys

- Tempo band: **84-124 BPM**.
- Key set (closely related, all within one or two sharps of each other): **D major** (home), **B minor**,
  **E minor**, **G major**.
- Meter: 4/4 throughout. A 3/4 closer was considered and dropped because the motifs are written in 4/4 (see
  REPORT.md, "motif reuse across meters").

## 3. Harmonic signature

**bVI - bVII - I** (in major: Bb - C - D in D major; in minor its natural form VI - VII - i: G - A - Bm). Every
track uses it at least once as a loop ending that resolves onto the tonic at the next downbeat, or in its outro.

## 4. Instrument palette (General MIDI) and whole-mix register layout

| part | GM program | role in MGL | register band | notes |
|---|---|---|---|---|
| bass | 38 Synth Bass 1 (synth tracks), 33 Fingered Bass (acoustic tracks) | BASS | E1..G#2 | gate range for BASS starts at E1 (28); `bi_*` engines need >= 15 semitones |
| pad / strings | 89 Warm Pad, 48 String Ensemble | PAD | A2..E4 (B2..E4 in B minor / G major) | one sustained harmony part per band per section (see rule below) |
| keys / chords | 4 Electric Piano, 0 Grand Piano, 90 Polysynth | PIANO / CHORDS | same band as pad | `gv_*` piano engines need >= 24 semitones: not usable in this band |
| lead | 81 Saw Lead (energetic), 73 Flute (calm) | LEAD | G4..B5, written by hand | verse below chorus; chorus peak is the song's highest lead note except a bridge |
| arpeggio | 80 Square Lead | ARPEGGIO | C6..C7 | gate range for ARPEGGIO ends at C7 (96); muted where the lead goes above A5 |
| drums | channel 10 | DRUMS | | muted in calm intros; per-section engine changes for lift |

Rule added in revision (REPORT.md R2): **pad and keys must not sound together in the same band**. Alternate them by
section (keys in verses, pad/strings in choruses) or give one of them a band of its own.

## 5. Album motifs (MGL THEME lines, reference key D major)

```mgl
THEME BEACON { MOTIF A4 D5 E5 F#5 E5 E5 C#5 B4 A4; RHYTHM 1/4 1/8 1/8 1/4. 1/8 1/4 1/8 1/8 1/2 }
THEME TIDE { MOTIF F5 E5 D5 C5 Bb4 C5 D5 E5 D5; RHYTHM 1/4. 1/8 1/4 1/8 1/8 1/4. 1/8 1/4 1/4 }
```

- **BEACON** (2 bars, rising call). Harmonic context **I | V** (D | A): strong beats A4, F#5 | E5, A4 are chord tones.
- **TIDE** (2 bars, falling stepwise sigh). Harmonic context **bVI | bVII** (Bb | C): strong beats F5, D5 | C5, E5;
  its last note D5 resolves onto I at the next downbeat. TIDE carries the harmonic signature.
- Each is half a 4-bar loop, so a hook is "motif (2 bars) + own continuation (2 bars)", or the motif augmented x2.

### Transformation rules (what MGL 1 supports and what keeps the motifs in key)

MGL compiles `TRANSFORM TRANSPOSE n` (chromatic semitones), `INVERT <axis pitch>` (chromatic mirror),
`AUGMENT f`, `DIMINISH f`, `RETROGRADE` and `FRAGMENT a..b`, both in `THEME X FROM Y { ... }` and on phrase items.

| transform | keeps the motif diatonic when | effect on strong-beat chord fit |
|---|---|---|
| TRANSPOSE n | n moves the reference key to the target key (D major to B minor: -3; to E minor: +2 or -10; to G major: +5) | unchanged if the target loop uses the transposed harmonic context |
| INVERT axis | the axis is the scale's symmetry point: degree 2 of a major key (E in D major), degree 4 of its relative minor | the chord context changes: inverted BEACON fits iii/vi-type chords (Bm or Em | Am after transposition) |
| AUGMENT 2 | always | **weak-beat tones move onto strong beats**: re-harmonize under the augmented motif (done in "Long Watch") |
| change of meter | not supported by a transform | a 4/4 motif in 3/4 needs AUGMENT 3/4 and gives dotted-sixteenth rhythms |

## 6. Track list and arc slots (strategy 4.2 arc template)

| # | title | arc slot | key | tempo | plan energy (bar-weighted) | form |
|---|---|---|---|---|---|---|
| 1 | Ignition | opener: most energy and brightness | D major | 116 | 0.82 | intro 4, verse 16, chorus 16, verse 16, chorus 16, bridge 8, chorus 16, outro 4 (96 bars) |
| 2 | Long Watch | down: calm | B minor | 92 | 0.47 | intro 4, A 16, B 8, A 16, B 16, outro 8 (68 bars) |
| 3 | Squall Line | up: tempo peak | E minor | 124 | 0.78 | intro 8, verse 16, build 8, chorus 16, verse 16, build 8, chorus 16, outro 8 (96 bars) |
| 4 | First Light | closer: calmer but strong | G major | 84 | 0.52 | intro 4, verse 16, chorus 8, verse 8, chorus 16, outro 8 (60 bars) |

Energy alternates high-low-high-low; tempo peaks at track 3; the closer is calmer than the opener but ends on a broad
anthem chorus.

## 7. S0 song specs

**1. Ignition** - driving synth-pop, bright, four-on-the-floor verses and rock-beat choruses. D major, 116 BPM.
Verse I-V-vi-IV; chorus I-V-bVI-bVII, the signature resolving onto I at every loop restart. Hook idea: the album
exposition, BEACON then TIDE, untransformed; bridge on BEACON inverted around E5. Saw lead, square arpeggio on top,
warm pad plus polysynth ostinato in choruses. About 3:20.

**2. Long Watch** - downtempo, brushed drums, flute over electric piano. B minor, 92 BPM. A: i-iv-VII-III; B: the
signature VI-VII-i-i. Hook idea: TIDE down a minor third, answered by a short rise to F#5. Outro: TIDE augmented x2
over a re-harmonized G | Bm7 | A | F#7sus4 cadence, then a held B. About 3:00.

**3. Squall Line** - the tempo peak: broken-beat verses, four-on-the-floor choruses, arpeggio only in builds and
choruses. E minor, 124 BPM. Verse i-VI-III-VII; build iv-VI-VII-VII with a stepwise rise; chorus i-iv-VI-VII.
Hook idea: BEACON inverted and moved to E minor (now falling), answered by a leap to A5. Outro: TIDE up a tone over
VI-VII-i. About 3:05.

**4. First Light** - calm acoustic closer: piano verses, strings in choruses, brushes, flute verse lead and a saw lead
for the anthem chorus (echoing the opener). G major, 84 BPM. Verse I-vi-IV-V; chorus 8-bar I-vi-V-V-I-vi-IV V-I.
Hook idea: BEACON up a fourth and augmented x2 (broad anthem), answered by a cadence to G. Outro: TIDE up a fourth
over bVI-bVII-I (Eb | F | G | G). About 2:50.
