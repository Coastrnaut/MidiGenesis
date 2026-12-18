THE TEXT FORMAT

One statement per line. A line starting with # is a comment. Bars and steps count from 1. One step is one sixteenth: step 1 is beat one, step 5 beat two, step 9 beat three, step 13 beat four. Spaces inside grids and the sign | mean nothing; use them to see the beats. Notes are written C4 (middle C), Eb2, F#5; low drop-D string = D2, bass one octave lower = D1.
Everything below "IF YOU WANT MORE" is optional. N lines give full freedom whenever a grid is too coarse.

HEADER
SONG "Title"
TEMPO 120                 quarter notes per minute
METRE 4/4
PART GL guitar pan=24     a guitarist with two sounds at once: muted chugs (program 28) and open distortion (program 30); open=29 is a lighter amp
PART GR guitar open=29 pan=104
PART BA notes program=34 pan=64 vol=104
PART KT drums kit=16      one only; kit 16 power, 24 electronic, 25 analogue machine, 0 standard
PART MT anvil             layered factory hits (low metal, thump and cymbal, ready-made)
Any other instrument is a notes part: name, program (General MIDI from 0), pan and vol 0-127, rev (reverb 0-127), cho (chorus).
Room for: 2 guitars, drums, 1 anvil part and up to 9 notes parts. Loudness that has worked: bass vol=104, synth bass 102-112, lead 90-96, second melody 88, choir 92, pad 76-84, arpeggio 92, bell 106.

PATTERNS: one part each, any number of bars
PAT name PART             then its lines; each G, M, S or A line starts on a new bar, after the line before, and fills whole bars
G grid : notes            for guitars: X accented chug, x soft chug, O open chord, - keeps ringing, . silence. One note name per X, x or O; D2*4 means four times; one single name serves all hits.
                          for notes parts: X O x o g from loud to ghost, - keeps ringing, . silence
M D5 6 C5 2 r 4           melody: note and length in steps, r = rest; @95 sets loudness from there on
S D2 . D3 D2              machine: one entry per step, . = rest
A a... .... A... ..f.     anvils: a small clank, A large hit, f far away
kick X...x... X.x.....    drum parts: one line per drum, all starting at the pattern's bar 1 (or at the last BAR line). X accent, x normal, o soft, g ghost. Drums: kick kick2 snare snare2 rim clap hat pedal open crash crash2 china ride ridebell splash tom1 tom2 tom3 tom4 tom5 tom6 block vibra cabasa shaker tamb cowbell
BAR 3                     go to bar 3 of the pattern (to write there, or to put drums in a later bar)
Chords after a note name: D2+ root and fifth, D2++ with octave, D2t tritone, D2f fourth, D2o octave, D2m and D2M triads; any other: [D3 A3 F4].
Marks after a note: ! accent, ' short, / slides up into the note, \ falls off at the end, ~ vibrato. Example: M D5!/ 6 C5 2 A4~ 8
Repeats: (D2 . D3 D2)x4 in note lists, (X..x)x4 in grids.

SECTIONS: the song in order
SECTION "Verse 1a" bars=4
1-4 riffA                 bars of the section, then the pattern; it repeats until the last bar given
1-3 drumsV                drums and anvils add up; write several patterns over each other
4 fillTwo
4 riffEnd over             over = replaces what this part plays there; without it both sound together
3-4 bassUp up=5 vel=-10   up = half steps, vel = loudness added
4:9-16 mute ALL           silence from step 9 to 16 of bar 4 (or name the parts: mute GL KT); ringing notes stop too, add the word ring to let them ring

THE LAST LINE of the song must be
END OF SONG

IF YOU WANT MORE
N 1:0.7:D2:118 4.5:3:D3,A3,F4:120      exact notes: step:length:notes:loudness (decimals allowed, steps counted from the current bar and may pass its end; drum names work too). N does not move to a new bar: write BAR first.
PAT riffB = riffA         a copy to change: CLEAR 4 or CLEAR 2:9-16 removes notes there, DROP hat removes a drum, BAR 4 and new lines add, BARS 2 shortens
PAT x PART unit=4/3       one character or length 1 = 4/3 sixteenths (triplet eighths); unit=2 eighths, unit=0.5 thirty-seconds. metre=7/8 if it differs from the header, len=0.5 shorter machine notes, vel=-8 the whole pattern softer.
BEND 9 0 > -2 4           inside a pattern: pitch bend at step 9, from 0 to -2 half steps over 4 steps (range 2)
DIP 5 -1 4                tremolo-bar dip. SWELL 1 40 > 120 16: loudness ramp, which stays at its last value until the next SWELL (normal is 127). CC 91 1 20 > 90 16: any controller. PUMP 50: the part ducks on every beat. PROGRAM 1 24: change the sound.
In sections: once (don't repeat), loop (run freely over the bar lines, for polymetric machines), from=3 (start at the pattern's bar 3), skip=4,8 (leave out these bars), fade=40>110 (loudness in percent across the range)
TEMPO 3-4 120 > 70        in a section: real slow-down over bars 3-4; TEMPO 5 120 sets it back
METRE 8 5/4               in a section: one bar of another length; SECTION "x" bars=4 metre=7/8 for a whole section
