THE TEXT FORMAT

One statement per line. A line starting with # is a comment. Bars and steps count from 1. One step is one sixteenth: step 1 is beat one, step 5 beat two, step 9 beat three, step 13 beat four. Spaces inside grids and the sign | mean nothing; use them to see the beats. Notes are written C4 (middle C), Eb2, F#5; low drop-D string = D2, bass one octave lower = D1.
Everything below "IF YOU WANT MORE" is optional. N lines give full freedom whenever a grid is too coarse.

HEADER
SONG "Title"
TEMPO 120                 quarter notes per minute
METRE 4/4
KEY D Eb F G A Bb C       the notes of the scale (used by steps= below)

THE LANES (each becomes its own track; they exist already, only use their names)
KIT       a drum kit; its drums go to separate tracks by themselves: kick kick2 | snare snare2 rim clap | hat pedal open | crash crash2 china ride ridebell splash | tom1 tom2 tom3 tom4 tom5 tom6 | machine percussion: block vibra cabasa shaker tamb cowbell
ANVIL     layered factory hits, ready-made; they go to the tracks METAL and IMPACT
BASS      picked bass, D1 to about G2
SUB       sub bass, only C1 to about A1, long and simple
SEQ       sequenced synth bass
GTL GTR   left and right guitar: chugs and riffs
GTW       guitar, wide chords and long drones
GTS       guitar, lead lines and squeals
CLEAN     clean guitar
LEAD      lead synth          LEAD2  harmony or double of the lead
ARP       arpeggio            STAB   short chord stabs
PAD       dark pad            CHOIR  STRINGS
PIANO     piano and bells     DRONE  one long low or noisy tone
RISE      risers and reverse effects: one long note ending where the hit comes (M C4 16)
You may name a preview sound by General MIDI number (from 0): SOUND LEAD 80, SOUND PIANO 14, SOUND KIT 24 (kits: 16 power, 24 electronic, 25 analogue, 0 standard).

PATTERNS: one lane each, any number of bars
PAT name LANE             then its lines; each G, M, S or A line starts on a new bar, after the line before, and fills whole bars
                          BEND, SWELL, DIP, CC and PUMP do not move to a new bar: they act on the bar where the next line would start. Write them BEFORE the notes they shape (or write BAR n first); a control after the last line of a pattern is lost without a message.
G grid : notes            for guitars (GTL GTR GTW GTS): X accented chug, x soft chug, O open chord, - keeps ringing, . silence. One note name per X, x or O; D2*4 means four times; one single name serves all hits.
                          Guitar lanes take G and M lines only (no S); for tremolo write short M notes.
                          for other lanes: X O x o g from loud to ghost, - keeps ringing, . silence
M D5 6 C5 2 r 4           melody: note and length in steps, r = rest; @95 sets loudness for the rest of this line only; the next M line starts again at 100, so repeat @ on every line. Also for pads: M [D3 A3 F4] 16
S D2 . D3 D2              machine: one entry per step, . = rest
A a... .... A... ..f.     for ANVIL: a small clank, A large hit, f far away
kick X...x... X.x.....    for KIT: one line per drum, all starting at the pattern's bar 1 (or at the last BAR line). X accent, x normal, o soft, g ghost
BAR 3                     go to bar 3 of the pattern (to write there, or to put drums in a later bar)
Chords after a note name: D2+ root and fifth, D2++ with octave, D2t tritone, D2f fourth, D2o octave, D2m and D2M triads; any other: [D3 A3 F4].
Marks after a note: ! accent, ' short (M lines only; in G grids and S lines use the pattern's len=), / slides up into the note, \ falls off at the end, ~ vibrato. Example: M D5!/ 6 C5 2 A4~ 8
Repeats: (D2 . D3 D2)x4 in note lists, (X..x)x4 in grids.

SECTIONS: the song in order
SECTION "Verse 1a" bars=4
1-4 riffA, bassA, beatA   bars of the section, then the patterns, separated by commas; each repeats until the last bar given
4 fillTwo                 drums and anvils add up
4 riffEnd over            over = replaces what this lane plays there; without it both sound together
3-4 bassA up=5 vel=-10    up = half steps, vel = loudness added (write vel=10, never vel=+10)
1-4 SUB from BASS min=3   a derived lane: takes the notes another lane plays here. Options: up=-12 half steps, steps=-2 scale steps (a third below, within KEY), min=3 / max=1 only notes at least / at most that many steps long, later=3 echo three steps later, len=0.5 new length, vel=-15 (never vel=+15), top=1 only the top note
4:9-16 mute ALL           silence from step 9 to 16 of bar 4 (or name lanes: mute GTL KIT); ringing notes stop too, add the word ring to let them ring

THE LAST LINE of the song must be
END OF SONG

IF YOU WANT MORE
LAYER LEAD2 from LEAD steps=-2 vel=-12 in "Chorus 1" "Last chorus"     the same for whole sections, written once in the header; it stays out of sections where that lane has music of its own
N 1:0.7:D2:118 4.5:3:D3,A3,F4:120      exact notes: step:length:notes:loudness (decimals allowed, steps counted from the current bar and may pass its end; drum names work too). N does not move to a new bar: write BAR first.
PAT riffB = riffA         a copy to change: CLEAR 4 or CLEAR 2:9-16 removes notes there (in this pattern only; CLEAR 1:7 removes from step 7 to the end of bar 1), DROP hat removes a drum, BAR 4 and new lines add, BARS 2 shortens
PAT x LANE unit=4/3       one character or length 1 = 4/3 sixteenths (triplet eighths); unit=2 eighths, unit=0.5 thirty-seconds. metre=7/8 if it differs from the header, len=0.5 shorter machine notes, vel=-8 the whole pattern softer.
BEND 9 0 > -2 4           pitch bend at step 9 of the current bar (1-16 in 4/4; use BAR n for later bars), from 0 to -2 half steps over 4 steps (range 2)
DIP 5 -1 4                tremolo-bar dip. SWELL 1 40 > 120 16 (written before the notes, step 1 of the current bar): loudness ramp, which stays at its last value until the next SWELL (normal is 127). Keep a ramp within the pattern's length: a longer one restarts on every repeat and overlaps itself. CC 1 1 0 > 90 16: any controller. PUMP 50: the lane ducks on every beat.
In sections: once (don't repeat), loop (run freely over the bar lines, for polymetric machines), from=3 (start at the pattern's bar 3), skip=4,8 (leave out these bars), fade=40>110 (loudness in percent across the range)
TEMPO 3-4 120 > 70        in a section: real slow-down over bars 3-4; TEMPO 5 120 sets it back
METRE 7/8 = 14 steps a bar, 3/4 = 12, 6/8 = 12, 9/8 = 18, 12/8 = 24, 5/4 = 20, 11/8 = 22; METRE 5/8+6/8 = one bar of 22 steps, the second half begins at step 11
METRE 8 5/4               in a section: one bar of another length; SECTION "x" bars=4 metre=7/8 for a whole section
