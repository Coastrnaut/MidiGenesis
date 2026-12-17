THE TEXT FORMAT

One statement per line. A line starting with # is a comment. Bars and steps count from 1. One step is one sixteenth: step 1 is beat one, step 5 beat two, step 9 beat three, step 13 beat four. Spaces inside grids and the sign | mean nothing; use them to see the beats. Notes are written C4 (middle C), Eb2, F#5; bass open E string = E1.
Everything below "IF YOU WANT MORE" is optional. N lines give full freedom whenever a grid is too coarse: exact decimal onset, length and loudness.

HEADER
SONG "Title"
TEMPO 102                 quarter notes per minute
METRE 4/4
SWING 56                  sixteenth swing, written into the timing: the second sixteenth of every eighth-note pair starts at this percent of the pair.
                          50 = straight. A swung pocket uses 54 to 59 (at 56, steps 1 and 2.12 form the pair). Applied once, by the builder, to every
                          sixteenth-grid pattern; triplet patterns (unit=4/3) keep their own timing. Don't also write the delay by hand.
KEY E F# G A B C# D       the notes of the scale (used by steps= below)

THE 27 LANES (each becomes its own named track; they exist already, only use their names; a lane may stay silent)
KIT       the drum kit; each drum goes to its own track by itself:
          01 kick: kick kick2 | 02 snare: snare snare2 rim sidestick | 03 hi-hat: hat pedal open | 04 cymbals: ride ridebell crash crash2 splash china | 05 toms: tom1 .. tom6
          06 hand drums: conga (open high) congamute congalow bongo bongolow timbale timbalelow
          07 hand percussion: shaker tamb clap cowbell cabasa claves guiro guirolong block blocklow agogo agogolow tri triopen vibra maracas
          (KICK SNARE HATS CYM TOMS CONGA PERC may also be used as lanes of their own, with the same drum names)
BASS      08 electric bass, finger, muted and slap, about B0 to G3
SYNB      09 synth bass, mono                       (choose BASS or SYNB as the low-end owner per section)
GTL       10 scratch guitar: muted, short single notes and dead strums
GTR       11 chord chops guitar: short two- or three-note upper voicings
GTS       12 lead guitar
CLAV      13 clavinet, clipped counter-riff         EP     14 electric piano, longer chords in the clav's holes
ORGAN     15 organ, answers and swells              PIANO  16 acoustic piano, only where it owns the comp
TPT       17 trumpet, E3 to C6, the top line        SAX    18 alto sax, Db3 to A5, inner answer
BONE      19 trombone, E2 to D5, moving lower voice SOLO   20 tenor sax, Ab2 to E5, solo or response
STRINGS   21 strings, disco lifts and sweeps        LEAD   22 mono synth lead, short release
SYNPAD    23 brass pad, a held electronic voice while the horns breathe
VOX       24 vocal answer, wordless short vowels, E2 to A5
TALK      25 talking synth, a mono line that speaks (instrumental)
VIBES     26 vibes and bells, damp after the answer
FX        27 percussion pickup: a reversed hit into a named entrance (M C4 8 ending where the entrance lands); usually empty
You may name a preview sound by General MIDI number (from 0): SOUND LEAD 80, SOUND BASS 36 (slap). Kits: 0 standard, 8 room, 24 electronic, 25 analogue.

LOUDNESS IS PART OF THE MUSIC
Letters, loud to soft: X O x o g h. Drums: X 120, x 94, o 72, g 40, h 26. Other lanes: X 112, O 104, x 90, o 72, g 44, h 28. M lines: @95 sets the loudness from there on. N lines: exact.
Starting ranges: kick 88-116; snare backbeat 92-116 and ghosts 24-55; hats 42-82 with accents 83-102; cymbals and toms 65-112; hand drums 45-95;
bass 55-96 and pops 98-115; scratch guitar 38-72 and chops 72-99; clav 52-99; other comping keys 48-88; horn stabs 82-108; leads 67-103; pads, voices, vibes and the pickup 40-90.
A flat line of equal loudness on drums, bass or the rhythm guitars is refused by the factory.

ARTICULATION IS A NOTE CHOICE (no keyswitches, no selector notes)
- Bass: fingered notes normal (x o); muted pickups very short and soft (g h with ' or a length of 0.5); thumb slap = a low accented short note (X'), pop = an accented short note an octave or more up (X' about 100-115). Rare, on purpose.
- Scratch guitar: dead strums = g or h at length 0.3 to 0.5; pitched scratch notes 0.3 to 0.65 steps long.
- Chops, clav and horn stabs are short: chops and clav 0.25 to 0.65 steps, horn stabs 0.5 to 1.5. Falls: \ after a note. Slides into a note: /.

PATTERNS: one lane each, any number of bars
PAT name LANE             then its lines; each G, M or S line starts on a new bar, after the line before, and fills whole bars
G grid : notes            X O x o g h from loud to ghost, - keeps ringing, . silence; one note name per hit; E1*4 means four times; one single name serves all hits.
                          A hit without - lasts the pattern's len (default 0.8 steps): PAT chop GTR len=0.5 makes every hit half a sixteenth.
M E2 6 D2 2 r 4           melody: note and length in steps, r = rest; @95 sets loudness from there on. ' after a note = short (40% of its length). Also for chords: M [E3 G3 D4] 16
S E1 . E2 E1              machine: one entry per step, . = rest (synth bass, arpeggios)
kick X...x... X.x.....    for KIT: one line per drum, all starting at the pattern's bar 1 (or at the last BAR line). X x o g h
BAR 3                     go to bar 3 of the pattern (to write there, or to put drums in a later bar)
Chords after a note name: E2+ root and fifth, E2o octave, E2m and E2M triads; any other: [E3 G#3 D4].
Marks after a note: ! louder, ' short, / slides up into the note, \ falls off at the end, ~ vibrato. Example: M E4!/ 6 D4 2 B3~ 8
Repeats: (E1 . E2 E1)x4 in note lists, (X..x)x4 in grids.

SECTIONS: the song in order
SECTION "Verse 1a" bars=4
1-4 bassA, chopsA, beatA  bars of the section, then the patterns, separated by commas; each repeats until the last bar given
4 fillTwo                 drums add up
4 bassEnd over            over = replaces what this lane plays there; without it both sound together
3-4 bassA up=5 vel=-10    up = half steps, vel = loudness added
SWING 58                  this section swings differently (the header value is the default)
4:9-16 mute ALL           silence from step 9 to 16 of bar 4 (or name lanes: mute GTL KIT); ringing notes stop too, add the word ring to let them ring

THE LAST LINE of the song must be
END OF SONG

IF YOU WANT MORE
LAYER VOX from TPT steps=-2 vel=-12 in "Chorus 1" "Last chorus"     a derived lane for whole sections, written once in the header. Options: up=-12 half steps, steps=-2 scale steps (within KEY), min=3 / max=1 only notes at least / at most that many steps long, later=3 echo three steps later, len=0.5 new length, vel=-15, top=1 only the top note. In a section: 1-4 SAX from TPT steps=-2
N 1:0.4:E1:96 2.5:0.3:E2:108      exact notes: step:length:notes:loudness (decimals allowed, steps counted from the current bar and may pass its end; drum names work too). N does not move to a new bar: write BAR first. Swing is still applied to N notes.
PAT bassB = bassA         a copy to change: CLEAR 4 or CLEAR 2:9-16 removes notes there, DROP hat removes a drum, BAR 4 and new lines add, BARS 2 shortens
PAT x LANE unit=4/3       one character or length 1 = 4/3 sixteenths (triplet eighths); unit=2 eighths, unit=0.5 thirty-seconds. metre=7/8 if it differs from the header, len=0.5 shorter notes, vel=-8 the whole pattern softer,
                          swing=50 this pattern straight inside a swung song (or another amount), late=8 the whole pattern 8% of a sixteenth behind the beat (late=-5 ahead; -50 to 50).
BEND 9 0 > -2 4           inside a pattern: pitch bend at step 9, from 0 to -2 half steps over 4 steps (range 2)
SWELL 1 40 > 120 16: loudness ramp, which stays at its last value until the next SWELL (normal is 127). CC 1 1 0 > 90 16: any controller.
In sections: once (don't repeat), loop (run freely over the bar lines), from=3 (start at the pattern's bar 3), skip=4,8 (leave out these bars), fade=40>110 (loudness in percent across the range)
TEMPO 3-4 102 > 80        in a section: real slow-down over bars 3-4; TEMPO 5 102 sets it back
METRE 7/8 = 14 steps a bar, 3/4 = 12, 6/8 = 12, 12/8 = 24, 5/4 = 20; METRE 3/8+4/8 = one bar of 14 steps, the second group begins at step 7
METRE 8 5/4               in a section: one bar of another length; SECTION "x" bars=4 metre=7/8 for a whole section
