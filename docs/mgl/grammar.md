# MGL 1 text grammar

This page is the complete reference for the text form of MGL 1: every reserved keyword and every statement and
item form a plan can use, each with an example that validates. The JSON form is defined by
[mgl-1.schema.json](mgl-1.schema.json); the machine-readable grammar is `docs/mgl/grammar/mgl-1.ebnf`
([mgl-1.ebnf](grammar/mgl-1.ebnf), JSON form [mgl-1.grammar.json](grammar/mgl-1.grammar.json)), printed by
`midigenesis mgl grammar`. The rules and worked examples for people, MCP clients and models are in
[model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md); how each construct is realized (compiled, validated or
recorded only) is in [coverage-matrix.md](../../tests/resources/generated/reference/mgl/coverage-matrix.md).

## Lexical rules

- Source is UTF-8 (an optional BOM is ignored). Outside strings and comments only ASCII is allowed
  (`mgl.lex.non_ascii`).
- Comments: `// to the end of the line` and `/* block */` (block comments do not nest).
- Statements are separated by line breaks or `;`. Inside `{ }` items are separated by `;`.
- Keywords are reserved words written in upper case exactly (`TRACK`, not `track`). A word that is not in the keyword
  list is an identifier. Enumerated values (`VERSE`, `STACCATO`, `DROP2`, `SNAP` ...) are identifiers and may be
  written in either case; they are stored lowercase.
- Names (sections, harmonies, themes, phrases, tracks, parameters) are identifiers of 1..64 ASCII letters, digits
  or `_`, starting with a letter or `_`. A keyword may also be used as a name where the grammar expects a name.
- Numbers: integers (`128`, `-2`), decimals (`0.35`) and fractions. Fractions are durations or ratios: `1/4`,
  `1/8.` (dotted), `1/2..` (double dotted), `1/8t` and `1/8t3:2` (tuplets). Fractions cannot be negative.
- Strings are `"double quoted"` on one line (escapes `\n`, `\t`, `\r`, `\"`, `\\` and `\u{XXXX}`).
- Symbols: pitches (`C4` = MIDI 60, `F#3`, `Bb-1`), chords (`Dm7`, `Bb/D`, `Gsus4`, `Bm7b5`) and roman numerals (`ii`,
  `V7/V`, `#iv`, `bVII`). In a minor key `III`, `VI` and `VII` are already the lowered chords (`VI` in D minor is Bb); a `b` lowers
  them once more, and the plan is warned (`mgl.harm.flat_on_lowered`).
- Punctuation: `{ } [ ] ; , | = ..`. Anything else (`$`, `` ` ``, `\`, `&`, `<`, `>`, `!`) is
  `mgl.lex.unexpected_char`: MGL has no expressions, paths or shell syntax.

## Document

```text
document  = "MGL" Integer { [";"] statement } [";"] EOF ;
statement = composition | ppq | pickup | tempo | key | scale | meter | section | harmony
          | theme | phrase | track | patch ;
```

The first statement must be the header `MGL 1` (`mgl.parse.missing_header`; other versions are
`mgl.parse.unsupported_version` and are never migrated silently). `COMPOSITION`, `GENRE`, `STYLE`, `CHANNELS`, `ARRANGE`, `PPQ`, `PICKUP`, `KEY`, `SCALE` and `TUNING` may
appear only once (`mgl.parse.duplicate_statement`). The canonical order written by `midigenesis mgl format` is
COMPOSITION, GENRE, STYLE (a style word kept with the song; it changes no note), CHANNELS, ARRANGE, PPQ, PICKUP, KEY, SCALE, TUNING (cents of each scale degree; realised in the exported MIDI), TEMPO, METER, SECTION, HARMONY, THEME, PHRASE, TRACK, PATCH.

Shared operands:

```text
name     = Identifier | Keyword ;          word  = Identifier | Keyword (stored lowercase) ;
number   = Integer | Decimal ;             pitch = Identifier | Symbol (scientific pitch) ;
duration = Fraction ;                      beat  = Integer | Fraction (1-based, no dots or tuplets) ;
position = "BAR" Integer [ "BEAT" beat ] ;
range    = "BAR" Integer | "BARS" Integer ".." Integer ;
```

## Header and global statements

```text
composition = "COMPOSITION" String ;
genre       = "GENRE" word ;                           (a preset id; fills open tracks)
style       = "STYLE" word ;                           (a free style word, 1-32 characters; recorded only)
channels    = "CHANNELS" "REPEAT" ;                    (more than 15 melodic tracks share channels; for a DAW)
arrange     = "ARRANGE" "ENERGY" ;                     (section ENERGY also shapes the arrangement)
ppq         = "PPQ" Integer ;                          (pulses per quarter note)
pickup      = "PICKUP" duration ;                      (anacrusis before bar 1)
tempo       = "TEMPO" number [ "BPM" ] [ "AT" position ] ;
cue         = "CUE" number "SECONDS" ;                 (the song ends on this time; before the first SECTION)
key         = "KEY" TONIC_MODE ;                       (D_MINOR, F#_DORIAN, Bb_MAJOR)
scale       = "SCALE" word ;                           (the notes of the engines, such as BLUES)
tuning      = "TUNING" word number { number } ;        (cents of each scale degree above the tonic, first 0)
meter       = "METER" N/D [ "AT" "BAR" Integer ] ;
```

`TEMPO` without `AT` sets the starting tempo; `BPM` is an optional unit word. `METER` takes digits only
(`6/8`, not `6/8.`). `SCALE` names the scale that the engines, `TRANSFORM DIATONIC` and `DEVELOPMENT` use, on the tonic of `KEY`
(C without `KEY`). Roman numerals, `MODULATE` and the key of the song keep to `KEY`. Without `SCALE` the mode of `KEY` is the scale.

`CUE n SECONDS` (MG-2339) states the length of a cue, for music that must end on a fixed time (a 30-second spot, a cue
to picture): 0 < n <= 3600 with at most 3 decimals, at most once, before the first SECTION. The compile adds one tempo change at
the first bar of the last section so that the last bar ends within 1 ms of the cue; bar counts, meters and every earlier tempo stay.
With a TEMPO change inside the last section only the part before that change is rescaled. A cue that needs a tempo more than 15%
away from the tempo there (or outside 20..400 BPM), or that comes before the last section starts, is refused with
`mgl.cue.unreachable`, which names the tempo needed and a bar count of the last section that would fit, or says that none would.
`midigenesis mgl inspect`
then also lists each section's start and end in seconds and a `cue` object (`seconds`, `end_seconds`, `tempo_bpm`, `bar`).

`ARRANGE ENERGY` (MG-3756) lets section `ENERGY` change the arrangement as well as the loudness. With it, each ENGINE cell of a
section with ENERGY e: pad, strings, arpeggio, winds, brass and percussion tracks rest when e is below 0.4 (a track `PARAM
energy_entry = x`, 0..1, sets its own entry for any role and is never passed to the engine); pitched tracks other than drums and
percussion keep the share 0.4 + 1.2 e of their onsets when e is below 0.5 (evenly chosen; a chord stays whole); from 0.7 pitched tracks other than
the bass also play their strong-beat notes an octave up where the register has room. THEME, PHRASE, PATCH and locked notes are not
touched. The compile note `mgl.compile.energy_arranged` counts the cells. Without the statement every plan compiles as before.
`midigenesis mgl contrast PLAN [--seed N] [--json]` lists, for each pair of neighbouring sections, what each track plays (onsets per
beat, mean velocity, range, whether it plays); it is a report, never a score.

```mgl
MGL 1
/* A block comment. */
COMPOSITION "Header demo" // the title
GENRE SYNTHWAVE
STYLE DREAMY
CHANNELS REPEAT
PPQ 960
PICKUP 1/8
KEY F#_DORIAN
TUNING JUST 0 203.91 315.641 498.045 701.955 905.865 1017.596
TEMPO 96 BPM
TEMPO 104 AT BAR 3 BEAT 3
TEMPO 88.5 BPM AT BAR 5
METER 4/4
METER 7/8 AT BAR 5
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.6; TENSION 0.3; HARMONY loop }
SECTION OUTRO 1 BAR { TYPE OUTRO; ENERGY 0.4; HARMONY loop }
HARMONY loop { F#m | E | D | C#m }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4 }
PATCH TRACK PAD BAR 0 { NOTE C#4 AT BAR 0 BEAT 9/2 LENGTH 1/8 }
```

`GENRE` (MG-3763) fills what a track leaves open from the preset's part for the track's role (its `ROLE`, else its
`INSTRUMENT`'s role): a track with no `ENGINE`, `THEME`, IN material or `PATCH` takes the preset's engine, and a track
with no `INSTRUMENT` and no `PROGRAM` takes the preset's instrument. Each fill is a note
`mgl.compile.genre_default` (`track BASS: ENGINE bass_syncopated from GENRE funk`); nothing the plan states changes, a
role the preset has no part for is left as written, and a plan without `GENRE` compiles exactly as before.

## SECTION

```text
section = "SECTION" name Integer ( "BARS" | "BAR" ) [ "{" sitem { ";" sitem } [";"] "}" ] ;
sitem   = "TYPE" word
        | "ENERGY" number [ "TO" number ]
        | "TENSION" number
        | "VELOCITY" Integer [ "TO" Integer ]
        | range level
        | "HARMONY" name
        | "ENDING" ( "HIT" [ "AT" "BEAT" beat ] | "FADE" [ Integer ( "BARS" | "BAR" ) ] ) ;
level   = "INTENSITY" number [ "POLYPHONY" Integer ] | "POLYPHONY" Integer ;
```

Sections run in order from bar 1 and define the form. `TYPE` is the section type (`INTRO`, `VERSE`, `CHORUS`,
`BRIDGE`, `OUTRO` ...). `ENERGY a TO b` ramps note velocities across the section (MG-894): every note of the section,
on every track (engine, THEME, PHRASE and drum notes alike), has its velocity multiplied by (0.6 + 0.4 e) / 0.8, where
e = a + (b - a) t and t is the note's onset position in the section from 0 at its start towards 1 at its end. A single
`ENERGY a` is the constant ramp a. Energy 0.5 is neutral (factor 1; a section without `ENERGY` keeps its velocities, as with `ENERGY 0.5`),
energy 0 gives 0.75 and energy 1 gives 1.25, so higher energy is always louder, with no dead zone. The factor acts
after the `TENSION` dynamics below; the result is rounded to the nearest whole number and kept within 1..127. Drum
engines also receive the start energy as their pattern energy (threshold response, MG-653); a track `PARAM energy` or
`PARAM energy_velocity` changes only the engine's own response. `VELOCITY a TO b` (1..127) says how loud each bar is: the
notes of every track in a bar are moved together until their mean is on the straight line from a in the first bar to b in
the last; `VELOCITY a` is the same mean in every bar. Accents stay, and are made smaller only where they would pass 1..127.
It acts after `ENERGY` and `TENSION` and so decides; `PATCH` notes and locked notes keep their velocity.
`BAR n` or `BARS a..b` gives single bars of the section, counted from 1, a level of their own; a bar has at most one. `INTENSITY`
(0..1) multiplies the velocities with the factor of `ENERGY`, after `VELOCITY`; 0.5 changes nothing. `POLYPHONY n` (1..16, not for
drums) lets at most n notes that start in the bar sound together in a track: the highest and the lowest note stay longest, and a held
note ends where a new one needs its place. Example: `SECTION B 4 BARS { BARS 1..2 POLYPHONY 1; BAR 3 INTENSITY 0.2 }`.
`ENDING` (MG-3759, only on the last section) ends the song after every other change: `ENDING HIT [AT BEAT b]` cuts every track at beat b
(default 1) of the last bar and holds one final hit to the end, at the loudest velocity of the bar before it (drums kick 36 and crash 49,
bass the chord root, piano, pad, strings, guitar, chords and brass the chord, other roles the chord tone nearest their last note);
`ENDING FADE [n BARS]` lowers the velocities of the last n bars (default 2) on a straight line to 20 percent. Locked notes stay. `TENSION` (0..1) is stored on the
section (the planned curve that `tension.curve_correlation` measures against) and shapes the ENGINE notes of the
section; 0.5 is neutral, and a section without `TENSION` plays exactly as one with `TENSION 0.5`. With d = TENSION - 0.5:

- dynamics: every velocity is scaled by 1 + 0.3 d (TENSION 1: +15 %, TENSION 0: -15 %);
- pitch content (pitched tracks, not drums): a seeded share of 0.5 x 2|d| of the notes moves by one or two semitones,
  above 0.5 to a tension tone (a scale tone outside the sounding chord and the tonic triad), below 0.5 to a stable
  tone (a chord tone in the tonic triad). Bass notes on a chord change stay out of this step;
- number of notes (pitched tracks): with d above 0, a share |d| of the starts whose notes last at least half a beat is
  split in two halves; with d below 0, a share |d| of the starts off the strong beats is left out (never the first of a bar);
- octave (pitched tracks): up to a share |d| of the notes moves up an octave (d above 0) or down an octave (d below 0) where the
  range of the track allows it, bass notes on a chord change included.

Higher TENSION therefore raises the tonal tension proxy of the section and lower TENSION lowers it. THEME,
PHRASE and PATCH notes are written material and are not changed. The compose request projection of a plan carries
TENSION as the section's declared tension (no `mgl.compile.request_lossy` note) and the song engine applies the first
two points (dynamics and pitch content) to that section's engine notes. `HARMONY` selects the named harmony the section plays
(default `main`). Each item may appear once (`mgl.parse.duplicate_item`). The example above shows every section item.

## HARMONY

```text
harmony = "HARMONY" [ name ] "{" bars { ";" hitem } [";"] "}" ;
bars    = elem { "|" elem } ;
elem    = chord { chord } | "[" bars "]" [ x<N> ] ;   (x2, x4 ...; N >= 1, default 1)
hitem   = "VOICING" ( CLOSE | OPEN | DROP2 | DROP3 | SPREAD )
        | "CADENCE" ( AUTHENTIC | HALF | PLAGAL | DECEPTIVE ) [ "AT" "BAR" Integer ]
        | "MODULATE" TONIC_MODE "AT" "BAR" Integer
        | "LOCK" range ;
```

The default harmony name is `main`. Bars are separated by `|`; several chords in one bar split it evenly.
`[ ... ] x2` repeats a group (`x1` to `x64`; groups nest at most 8 deep, `mgl.parse.too_deep`). Harmony bar numbers in
`CADENCE`, `MODULATE` and `LOCK` count the expanded progression from 1.

- `VOICING` shapes the chords of `ENGINE` tracks that play chords (not leads, winds, brass, bass or drums), counted from the
  close position below the highest note: `CLOSE`; `OPEN` puts the second voice from the bottom an octave up; `DROP2` and
  `DROP3` put the second or third voice from the top an octave down (on three voices `DROP3` puts both the second and the third voice from the top an octave down, MG-2035; before, it gave the `DROP2` notes); `SPREAD` puts the
  lowest voice an octave down. Only a chord of three or more different notes that start together takes a shape (an octave is no
  new note). A chord without room in the track's `REGISTER`, or whose new notes would meet a note that still sounds, stays as
  the engine played it. Without a chord that follows it, `VOICING` warns `mgl.compile.no_effect`.
- `CADENCE` (repeatable) is checked against the chords at the given bar (default: the last bar) and shapes the ENGINE
  notes on the last chord of that bar every time a section plays it. The target is the tonic for AUTHENTIC, PLAGAL
  and DECEPTIVE (DECEPTIVE: the tonic of the preceding dominant, a tone of the deceptive chord) and the dominant's
  root or fifth for HALF. Lead, winds and brass tracks land their last note of the cadence chord on the nearest
  target pitch and hold it to the chord's end; for AUTHENTIC and DECEPTIVE the note before it steps in from the
  leading tone or scale degree 2. Bass tracks play the chord root at the start of the cadence chord and, except for
  HALF, of the chord before it. Chord, pad and other pitched tracks put the target on top and the root at the bottom of
  the cadence chord's attack. Drums, THEME, PHRASE and PATCH notes are not changed. Validation warns
  `mgl.compile.no_effect` only when no section playing the harmony reaches a goal bar with a pitched ENGINE track. A
  track whose `REGISTER` has no room for the target misses it: `compile` and `validate --lint` then name the cadence
  as declared but not realised (`lint.harmony.cadence_not_realised`); a wider `REGISTER` helps.
- `MODULATE` (repeatable) changes the key from the given bar on, so later roman numerals resolve in the new key. The
  compiler also writes a song key change (MIDI key signature, MusicXML key, project key map) at the score bar where the
  key in force changes, including the return to the plan key when a progression cycles; a change at the first bar sets
  the song key. The notes do not depend on these key changes.
- `LOCK BAR n` or `LOCK BARS a..b` (repeatable) protects harmony bars from changes by tools and agents.

```mgl
MGL 1
KEY C_MAJOR
SECTION A 6 BARS
SECTION B 4 BARS { HARMONY turn }
HARMONY main { [ C | Am ] x2 | F G | C; VOICING DROP2; CADENCE AUTHENTIC AT BAR 6; LOCK BAR 1; LOCK BARS 5..6 }
HARMONY turn { I | vi | IV | V7; CADENCE HALF; MODULATE G_MAJOR AT BAR 3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..D5 }
```

## THEME

```text
theme     = "THEME" name [ "FROM" name ] "{" titem { ";" titem } [";"] "}" ;
titem     = "MOTIF" ( pitch | "R" ) { pitch | "R" }
          | "INTERVALS" pitch ( Integer | "R" ) { Integer | "R" }
          | "RHYTHM" duration { duration }
          | "METER" N/D
          | "PICKUP" duration
          | "DEVELOPMENT" ( NONE | SEQUENTIAL | INVERSION | RETROGRADE | RETROGRADE_INVERSION
                          | AUGMENTATION | DIMINUTION | FRAGMENTATION )
          | "TRANSFORM" transform ;
transform = TRANSPOSE Integer | DIATONIC Integer | INVERT pitch | RETROGRADE | AUGMENT ratio | DIMINISH ratio
          | FRAGMENT Integer ".." Integer ;
ratio     = Integer | Fraction (positive, no dots or tuplets) ;
```

`MOTIF` lists pitches (`R` is a rest); `INTERVALS` gives a start pitch and semitone steps from the previous
sounding pitch (-127..127, `R` is a rest). `RHYTHM` gives one duration per motif item. `FROM` derives a theme from
another; `TRANSFORM` is repeatable and applied in order. `DEVELOPMENT` develops every second statement of the theme
when a track plays it. `MOTIF`, `INTERVALS`, `RHYTHM`, `METER`, `PICKUP` and `DEVELOPMENT` may appear once
each.

`DIATONIC n` moves a theme by n steps of the scale of `KEY` (C major without `KEY`), so it stays in the key: in C major
`C5 E5 G5` moved by 1 is `D5 F5 A5`. `TRANSPOSE n` moves by semitones; where that takes notes out of every key of the plan,
the check names them (`mgl.motif.out_of_key`).

`METER` says which meter the theme is written in; a theme made with `FROM` takes it over. Where a track plays the theme
in bars of another length, each written bar becomes one bar of the section: its first item falls on beat 1 and no note
crosses the bar line. A bar that is too long loses time at its longest notes, the last of equal ones first; a bar that
is too short holds its last item. Without `METER` the durations are used as written.

`PICKUP` gives the length of the theme's upbeat: its first notes and rests up to that length. The note after the upbeat is
on beat 1 of every section that starts with the theme. When the plan has a `PICKUP` at least as long and the theme starts in
bar 1, the first upbeat sounds right before bar 1; otherwise it is left out, in bar 1 with the warning
`mgl.compile.upbeat_silent`. Later statements follow without a gap, so each upbeat leads into the next bar. An upbeat that
ends inside a note, takes the whole theme or stands beside `METER` is refused (`mgl.motif.upbeat`).

```mgl
MGL 1
PICKUP 1/4
KEY C_MAJOR
SECTION A 4 BARS
THEME CALL { PICKUP 1/4; MOTIF G4 C5 E5 G5; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME CALL }
```

## PHRASE

```text
phrase = "PHRASE" name "{" pitem { ";" pitem } [";"] "}" ;
pitem  = "REST" duration | name { transform } ;
```

A phrase concatenates themes and other phrases, each optionally transformed (transform words follow the name
without `TRANSFORM`), with `REST` gaps. A track plays a phrase with `THEME <phrase>`.

```mgl
MGL 1
KEY D_MINOR
SECTION A 9 BARS
THEME MAIN { MOTIF D5 F5 R A5 G5; RHYTHM 1/4 1/8 1/8 1/4 1/4; DEVELOPMENT SEQUENTIAL }
THEME CELL { INTERVALS D5 3 R -4 2; RHYTHM 1/8 1/8 1/8 1/8 1/8 }
THEME VAR FROM MAIN { TRANSFORM TRANSPOSE 5; TRANSFORM INVERT D5; TRANSFORM AUGMENT 3/2; TRANSFORM FRAGMENT 1..3 }
THEME WALTZ { METER 3/4; MOTIF A4 C5 E5; RHYTHM 1/4 1/4 1/4 }
THEME BACK FROM CELL { TRANSFORM RETROGRADE; TRANSFORM DIMINISH 2 }
PHRASE LINE { MAIN; CELL TRANSPOSE 5 RETROGRADE; REST 1/16; BACK; VAR; REST 1/4 }
TRACK LEAD { ROLE LEAD; THEME MAIN }
TRACK ANSWER { ROLE LEAD; THEME LINE }
```

## TRACK

```text
track = "TRACK" name "{" kitem { ";" kitem } [";"] "}" ;
kitem = "ENGINE" Identifier
      | "ROLE" word
      | "FOLLOW" ( "HARMONY" [ Identifier [ SNAP | TRANSPOSE | RELATIVE ] ] | "TRACK" name )
      | "REGISTER" pitch ".." pitch
      | "THEME" name
      | "VARIATION" number
      | "PARAM" Identifier "=" number
      | "SECTIONS" name { "," name }
      | "CHANNEL" Integer
      | "PROGRAM" Integer
      | "DRUM_MAP" Integer { Integer }
      | "MAX_LEAP" Integer
      | "KEY_CHANGE" ( "FOLLOW" | "KEEP" )
      | "INSTRUMENT" name
      | "DENSITY" number
      | "IN" name "{" oitem { ";" oitem } [";"] "}" ;
oitem = "ENGINE" Identifier | "THEME" name | "DENSITY" number | "VARIATION" number
      | "PARAM" Identifier "=" number | "CC" Integer "=" Integer [ "TO" Integer ]
      | "ANCHOR" pitch "AT" position "LENGTH" duration [ "VELOCITY" Integer ] | "MUTE" ;
```

- `ENGINE` names a registered generator; a track without an engine plays its `THEME` (a theme or a phrase) or stays
  empty unless patched.
- `ROLE` is the musical role (`BASS`, `LEAD`, `PAD`, `PIANO`, `DRUMS`, `ARPEGGIO` ...). `REGISTER low..high` bounds
  the pitches. `CHANNEL` is the MIDI channel 1..16, `PROGRAM` the GM program 0..127, `INSTRUMENT` an instrument by
  name (`electric_bass`, `synth_lead`).
- `DRUM_MAP 36 38 42` (drum and percussion tracks) lists the notes the kit has, `MAX_LEAP 12` the largest step of the highest notes in
  semitones. The finished song, with its exact and locked notes, is checked: each note outside the kit (`mgl.compile.drum_map`) and
  each larger leap (`mgl.compile.max_leap`) is a warning with its bar, at most 20 of a kind in a track. No note is changed.
- `KEY_CHANGE FOLLOW` (the default, MG-3760) moves the THEME or PHRASE notes of a track by the tonic move of a `MODULATE` (the
  smaller way, a tritone down), before `FOLLOW HARMONY`; `KEY_CHANGE KEEP` plays them as written, and `mgl validate --lint` names the
  notes that are not in the new key (`lint.theme.key_mismatch`). Engine tracks already follow the key; plans without a modulation are
  unchanged.
- `FOLLOW HARMONY [name [SNAP|TRANSPOSE|RELATIVE]]` on a theme track bends the theme to the chords (SNAP moves strong-beat
  notes to chord tones, TRANSPOSE moves the theme with each chord root; `RELATIVE` (MG-2592) reads the theme against the
  key's tonic triad and its diatonic seventh and keeps each such note's role in the sounding chord, so C E G over A major
  is A C# E, while other notes keep their scale steps, or chromatic semitones, from the preceding role note). `FOLLOW TRACK t`, and FOLLOW HARMONY on an
  engine track that names another harmony than its sections play or a mode, change no note and warn `mgl.compile.no_effect` (MG-1401).
- `VARIATION v` moves about v/2 of engine notes to neighbouring chord tones; `DENSITY` (0..1) thins engine notes;
  `PARAM name = value` sets an engine parameter (repeatable, each name once).
- `SECTIONS a, b` limits the track to those sections. `IN <section> { ... }` overrides the engine, theme, density,
  variation or parameters in one section, or silences it with `MUTE`. `ANCHOR` (repeatable, MG-3812) fixes a note of the section,
  counted from its first bar; a melody is made around the anchors instead of the engine or theme
  ([Anchor notes](README.md#anchor-notes-mg-3812)). `IN` and `PARAM` are repeatable; every other item may appear once.
  The override `THEME name` may be followed by transform words as in a phrase item (MG-2370):
  `IN CHORUS { THEME MAIN TRANSPOSE 5 }` plays `MAIN` five semitones up in `CHORUS` only. The motif keeps its identity, and MGL JSON writes the list as
  `theme_transforms` (only with `theme`).

```mgl
MGL 1
KEY A_MINOR
TEMPO 100
SECTION VERSE 4 BARS { TYPE VERSE }
SECTION CHORUS 4 BARS { TYPE CHORUS }
HARMONY main { Am | F | C | G }
THEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }
THEME TUNE { MOTIF E4 G4 A4 G4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; CHANNEL 2; PROGRAM 33; DENSITY 0.8; VARIATION 0.2; SECTIONS VERSE, CHORUS; IN CHORUS { DENSITY 1 } }
TRACK LEAD { ROLE LEAD; THEME TUNE; INSTRUMENT synth_lead; FOLLOW HARMONY main SNAP; IN CHORUS { THEME HOOK } }
TRACK LINE { ENGINE contour_arch; ROLE LEAD; REGISTER C5..C6; PARAM rest = 0.1; IN VERSE { MUTE }; IN CHORUS { ENGINE contour_wave; VARIATION 0.4; PARAM rest = 0.2 } }
TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER A5..A6 }
```

## PATCH

```text
patch = "PATCH" "TRACK" name range "{" op { ";" op } [";"] "}" ;
op    = "CLEAR" [ NOTES | CONTROLS | ALL ]
      | "NOTE" pitch "AT" position "LENGTH" duration [ "VELOCITY" Integer ] [ "ARTICULATION" art ]
      | "VELOCITY" Integer
      | "ARTICULATION" art
      | "CC" Integer "=" Integer "AT" position
      | "BEND" Integer "AT" position
      | "PRESSURE" [ pitch ] Integer "AT" position ;
art   = NORMAL | STACCATO | LEGATO | ACCENT | TENUTO | MARCATO ;
```

A patch writes exact events into a bar region of a track after generation; locked material is never changed.
`CLEAR` alone clears everything in the region (`ALL`). `VELOCITY` (1..127) and `ARTICULATION` without `NOTE` apply to
every unlocked note of the region. `STACCATO`, `LEGATO`, `ACCENT`, `TENUTO` and `MARCATO` are each a mark for the score and for
instruments with key switches; it doesn't change length or velocity. For a short note write a shorter `LENGTH`, for an accent
a higher `VELOCITY`. Compile says so in one note, `mgl.compile.mark_only`. `CC n = v` writes controller n (0..127) with value v (0..127); `BEND` writes a pitch bend
-8192..8191. `PRESSURE` writes channel pressure, or with a pitch the poly pressure of that key (0..127). A patch needs at least one operation.

```mgl
MGL 1
TEMPO 100
SECTION A 4 BARS
TRACK LEAD { ROLE LEAD; PROGRAM 73 }
PATCH TRACK LEAD BARS 1..2 { CLEAR NOTES; NOTE C5 AT BAR 1 LENGTH 1/4 VELOCITY 96 ARTICULATION ACCENT; NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/8t3:2; CC 64 = 127 AT BAR 2; BEND -512 AT BAR 2 BEAT 3; PRESSURE 80 AT BAR 2 BEAT 4; PRESSURE E5 60 AT BAR 2 BEAT 4 }
PATCH TRACK LEAD BAR 1 { VELOCITY 80; ARTICULATION LEGATO }
PATCH TRACK LEAD BAR 3 { CLEAR }
```

## Keyword index

All 53 reserved keywords, with where each is used.

| Keyword | Used in |
|---|---|
| `ARTICULATION` | PATCH operation and NOTE option |
| `AT` | TEMPO, METER, CADENCE, MODULATE, NOTE, CC, BEND positions |
| `BAR` | positions, SECTION length (`1 BAR`) and level, LOCK and PATCH ranges |
| `BARS` | SECTION length and level, LOCK and PATCH ranges |
| `BEAT` | positions (`AT BAR n BEAT b`) |
| `BEND` | PATCH pitch bend |
| `BPM` | optional unit after TEMPO |
| `CADENCE` | HARMONY item |
| `CC` | PATCH controller event, IN override |
| `CHANNEL` | TRACK item |
| `CLEAR` | PATCH operation |
| `COMPOSITION` | statement (title) |
| `DENSITY` | TRACK item and IN override |
| `DEVELOPMENT` | THEME item |
| `ENERGY` | SECTION item |
| `ENGINE` | TRACK item and IN override |
| `FOLLOW` | TRACK item |
| `FROM` | THEME derivation |
| `HARMONY` | statement, SECTION item, FOLLOW target |
| `IN` | TRACK section override |
| `INSTRUMENT` | TRACK item |
| `INTERVALS` | THEME item |
| `KEY` | statement |
| `LENGTH` | PATCH NOTE duration |
| `LOCK` | HARMONY item |
| `METER` | statement, THEME item |
| `MGL` | header |
| `MODULATE` | HARMONY item |
| `MOTIF` | THEME item |
| `MUTE` | IN override |
| `NOTE` | PATCH operation |
| `PARAM` | TRACK item and IN override |
| `PATCH` | statement |
| `PHRASE` | statement |
| `PICKUP` | statement, THEME item |
| `PPQ` | statement |
| `PROGRAM` | TRACK item |
| `REGISTER` | TRACK item |
| `REST` | PHRASE item |
| `RHYTHM` | THEME item |
| `ROLE` | TRACK item |
| `SECTION` | statement |
| `SECTIONS` | TRACK item |
| `TEMPO` | statement |
| `TENSION` | SECTION item |
| `THEME` | statement, TRACK item and IN override |
| `TO` | SECTION ENERGY and VELOCITY, IN CC |
| `TRACK` | statement, FOLLOW target, PATCH target |
| `TRANSFORM` | THEME item |
| `TYPE` | SECTION item |
| `VARIATION` | TRACK item and IN override |
| `VELOCITY` | SECTION item, PATCH operation and NOTE option |
| `VOICING` | HARMONY item |

Contextual words that are not reserved (identifiers, any case): the enum values listed above, the repeat count
`x<N>`, `R` (rest), `SNAP`/`TRANSPOSE`/`RELATIVE` after `FOLLOW HARMONY name`, the transform operations and `NOTES`,
`CONTROLS`, `ALL` after `CLEAR`, the statement `ARRANGE`, the SECTION item `ENDING` with `HIT` and `FADE`, and the TRACK item
`KEY_CHANGE` with `KEEP`.

## Diagnostics

Parse errors carry codes such as `mgl.parse.expected`, `mgl.parse.unexpected_token`,
`mgl.parse.duplicate_statement`, `mgl.parse.duplicate_item`, `mgl.parse.unclosed_block`, `mgl.parse.too_deep`,
`mgl.parse.bad_repeat`, `mgl.parse.bad_key`, `mgl.parse.bad_meter`, `mgl.parse.bad_duration`,
`mgl.parse.bad_beat`, `mgl.parse.bad_pitch`, `mgl.parse.bad_chord`, `mgl.parse.bad_enum`,
`mgl.parse.bad_identifier` and `mgl.parse.bad_interval`, plus the `mgl.lex.*` codes. Statement errors resynchronize
at the next statement keyword or a later line; item errors at `;`, `}`, the next item keyword or a later line.
After parsing, the document is re-validated against the schema and the semantic rules (`midigenesis mgl validate`).

### Where a warning is in the song

`mgl validate` ends each warning with its place in the song, in brackets (MG-4024). The line and column of the plan stay at the start.

| Printed | Meaning |
|---|---|
| `(bar 5, tick 7680)` | the first bar, counted from 1, and the tick, counted from the start of the song. A pickup is bar 0 |
| `(first at bar 5, tick 7680; 3 places)` | it holds in three places; this is the first |
| `(whole track, from bar 5, tick 7680)` | it is about the track, which starts to play there |
| `(song bar 7, tick 12480; the message means bar 3 of theme T)` | the message counts the bars of a theme or harmony; the place gives the bar of the song |
| `(whole song, no bar)` | it is about the title, the tempo, the length or another property of the whole song |
| `(never played, no bar)` | no section plays this part of the plan |
| `(bar not known: the plan has errors)` | repair the errors first |
| `; no MGL line: the plan is JSON` | a JSON plan has a path in place of a line |
| `(no bar and no line: the list was cut)` | there are more messages than the list holds |

With `--json`, and in the answers of the MCP tools `mgl.validate`, `mgl.lint` and `mgl.format`, the same is in the object `place`: `lane`,
`section`, `section_bar`, `song_bar`, `tick`, `places`, `scope`, and `bar_reason` or `line_reason` when something is missing. `names` tells whose
bars the message counts. Errors have the object too; their printed line shows a place only when the bar is known.

The studio's windows and the `studio` commands of `midigenesis_ws` show the same messages without the place. To see the bar, run
`midigenesis mgl validate` on the plan.

## Reference: MGL 1 text grammar

This page is the complete reference for the text form of MGL 1: every reserved keyword of the lexer
(`src/mgl/lexer.cpp`) and every statement and item form the parser accepts (`src/mgl/parser.cpp`). It is written
for people who write plans by hand and for developers who change the language. The rules and worked examples for
people, MCP clients and models are in [model-reference.md](../../tests/resources/generated/reference/mgl/model-reference.md); how each construct is realized (compiled, validated or
recorded only) is in [coverage-matrix.md](../../tests/resources/generated/reference/mgl/coverage-matrix.md); the JSON form is defined by
[mgl-1.schema.json](mgl-1.schema.json).

The machine-readable grammar generated from the parser's production table is `docs/mgl/grammar/mgl-1.ebnf`
([mgl-1.ebnf](grammar/mgl-1.ebnf), JSON form [mgl-1.grammar.json](grammar/mgl-1.grammar.json); MG-724,
`midigenesis mgl grammar`); CTest `core.r6_mgl_grammar_conformance` proves it covers every lexer keyword and that a
sentence of every production parses. This page explains the grammar for people.

The original MG-149 grammar contract (`specs/149-mg-149-parser-and-ast/contracts/text-grammar.md`) is kept as a
historical record; it predates the MG-152..MG-155 and later additions and names only part of the keywords. This page
supersedes it. The checker `mg_repo_check mgl-grammar-doc` (CTest `docs.mgl_grammar_complete`) fails when a
lexer keyword is missing here, and validates every `mgl` example below with `midigenesis mgl validate`.

### Lexical rules

- Source is UTF-8 (an optional BOM is ignored). Outside strings and comments only ASCII is allowed
  (`mgl.lex.non_ascii`).
- Comments: `// to the end of the line` and `/* block */` (block comments do not nest).
- Statements are separated by line breaks or `;`. Inside `{ }` items are separated by `;`.
- Keywords are reserved words written in UPPERCASE exactly (`TRACK`, not `track`). A word that is not in the keyword
  list is an identifier. Enumerated values (`VERSE`, `STACCATO`, `DROP2`, `SNAP` ...) are identifiers and may be
  written in either case; they are stored lowercase.
- Names (sections, harmonies, themes, phrases, tracks, parameters) are identifiers of 1..64 ASCII letters, digits
  or `_`, starting with a letter or `_`. A keyword may also be used as a name where the grammar expects a name.
- Numbers: integers (`128`, `-2`), decimals (`0.35`) and fractions. Fractions are durations or ratios: `1/4`,
  `1/8.` (dotted), `1/2..` (double dotted), `1/8t` and `1/8t3:2` (tuplets). Fractions cannot be negative.
- Strings are `"double quoted"` on one line (escapes `\n`, `\t`, `\r`, `\"`, `\\` and `\u{XXXX}`).
- Symbols: pitches (`C4` = MIDI 60, `F#3`, `Bb-1`), chords (`Dm7`, `Bb/D`, `Gsus4`, `Bm7b5`) and roman numerals (`ii`,
  `V7/V`, `#iv`, `bVII`). In a minor key `III`, `VI` and `VII` are already the lowered chords (`VI` in D minor is Bb); a `b` lowers
  them once more, and the plan is warned (`mgl.harm.flat_on_lowered`).
- Punctuation: `{ } [ ] ; , | = ..`. Anything else (`$`, `` ` ``, `\`, `&`, `<`, `>`, `!`) is
  `mgl.lex.unexpected_char`: MGL has no expressions, paths or shell syntax.

### Document

```text
document  = "MGL" Integer { [";"] statement } [";"] EOF ;
statement = composition | ppq | pickup | tempo | key | meter | section | harmony
          | theme | phrase | track | patch ;
```

The first statement must be the header `MGL 1` (`mgl.parse.missing_header`; other versions are
`mgl.parse.unsupported_version` and are never migrated silently). `COMPOSITION`, `PPQ`, `PICKUP` and `KEY` may
appear only once (`mgl.parse.duplicate_statement`). The canonical order written by `midigenesis mgl format` is
COMPOSITION, PPQ, PICKUP, KEY, TEMPO, METER, SECTION, HARMONY, THEME, PHRASE, TRACK, PATCH.

Shared operands:

```text
name     = Identifier | Keyword ;          word  = Identifier | Keyword (stored lowercase) ;
number   = Integer | Decimal ;             pitch = Identifier | Symbol (scientific pitch) ;
duration = Fraction ;                      beat  = Integer | Fraction (1-based, no dots or tuplets) ;
position = "BAR" Integer [ "BEAT" beat ] ;
range    = "BAR" Integer | "BARS" Integer ".." Integer ;
```

### Header and global statements

```text
composition = "COMPOSITION" String ;
ppq         = "PPQ" Integer ;                          (pulses per quarter note)
pickup      = "PICKUP" duration ;                      (anacrusis before bar 1)
tempo       = "TEMPO" number [ "BPM" ] [ "AT" position ] ;
key         = "KEY" TONIC_MODE ;                       (D_MINOR, F#_DORIAN, Bb_MAJOR)
meter       = "METER" N/D [ "AT" "BAR" Integer ] ;
```

`TEMPO` without `AT` sets the starting tempo; `BPM` is an optional unit word. `METER` takes digits only
(`6/8`, not `6/8.`).

```mgl
MGL 1
/* A block comment. */
COMPOSITION "Header demo" // the title
PPQ 960
PICKUP 1/8
KEY F#_DORIAN
TEMPO 96 BPM
TEMPO 104 AT BAR 3 BEAT 3
TEMPO 88.5 BPM AT BAR 5
METER 4/4
METER 7/8 AT BAR 5
SECTION INTRO 4 BARS { TYPE INTRO; ENERGY 0.2 TO 0.6; TENSION 0.3; HARMONY loop }
SECTION OUTRO 1 BAR { TYPE OUTRO; ENERGY 0.4; HARMONY loop }
HARMONY loop { F#m | E | D | C#m }
TRACK PAD { ENGINE pad_voice_led; ROLE PAD; REGISTER C3..G4 }
PATCH TRACK PAD BAR 0 { NOTE C#4 AT BAR 0 BEAT 9/2 LENGTH 1/8 }
```

### SECTION

```text
section = "SECTION" name Integer ( "BARS" | "BAR" ) [ "{" sitem { ";" sitem } [";"] "}" ] ;
sitem   = "TYPE" word
        | "ENERGY" number [ "TO" number ]
        | "TENSION" number
        | "HARMONY" name ;
```

Sections run in order from bar 1 and define the form. `TYPE` is the section type (`INTRO`, `VERSE`, `CHORUS`,
`BRIDGE`, `OUTRO` ...). `ENERGY a TO b` ramps note velocities across the section. `TENSION` (0..1) is stored on the
section (the planned curve that `tension.curve_correlation` measures against) and shapes the ENGINE notes of the
section; 0.5 is neutral, and a section without `TENSION` plays exactly as one with `TENSION 0.5`. With d = TENSION - 0.5:

- dynamics: every velocity is scaled by 1 + 0.3 d (TENSION 1: +15 %, TENSION 0: -15 %);
- pitch content (pitched tracks, not drums): a seeded share of 0.5 x 2|d| of the notes moves by one or two semitones,
  above 0.5 to a tension tone (a scale tone outside the sounding chord and the tonic triad), below 0.5 to a stable
  tone (a chord tone in the tonic triad). Bass notes on a chord change stay out of this step;
- number of notes (pitched tracks): with d above 0, a share |d| of the starts whose notes last at least half a beat is
  split in two halves; with d below 0, a share |d| of the starts off the strong beats is left out (never the first of a bar);
- octave (pitched tracks): up to a share |d| of the notes moves up an octave (d above 0) or down an octave (d below 0) where the
  range of the track allows it, bass notes on a chord change included.

Higher TENSION therefore raises the tonal tension proxy (MG-262) of the section and lower TENSION lowers it. THEME,
PHRASE and PATCH notes are written material and are not changed. The compose request projection of a plan carries
TENSION as the section's declared tension (no `mgl.compile.request_lossy` note) and the song engine applies the first
two points (dynamics and pitch content) to that section's engine notes. `HARMONY` selects the named harmony the section plays
(default `main`). Each item may appear once (`mgl.parse.duplicate_item`). The example above shows every section item.

### HARMONY

```text
harmony = "HARMONY" [ name ] "{" bars { ";" hitem } [";"] "}" ;
bars    = elem { "|" elem } ;
elem    = chord { chord } | "[" bars "]" [ x<N> ] ;   (x2, x4 ...; N >= 1, default 1)
hitem   = "VOICING" ( CLOSE | OPEN | DROP2 | DROP3 | SPREAD )
        | "CADENCE" ( AUTHENTIC | HALF | PLAGAL | DECEPTIVE ) [ "AT" "BAR" Integer ]
        | "MODULATE" TONIC_MODE "AT" "BAR" Integer
        | "LOCK" range ;
```

The default harmony name is `main`. Bars are separated by `|`; several chords in one bar split it evenly.
`[ ... ] x2` repeats a group (`x1` to `x64`; groups nest at most 8 deep, `mgl.parse.too_deep`). Harmony bar numbers in
`CADENCE`, `MODULATE` and `LOCK` count the expanded progression from 1.

- `VOICING` shapes the chords of `ENGINE` tracks that play chords (not leads, winds, brass, bass or drums), counted from the
  close position below the highest note: `CLOSE`; `OPEN` puts the second voice from the bottom an octave up; `DROP2` and
  `DROP3` put the second or third voice from the top an octave down (on three voices `DROP3` puts both the second and the third voice from the top an octave down, MG-2035; before, it gave the `DROP2` notes); `SPREAD` puts the
  lowest voice an octave down. Only a chord of three or more different notes that start together takes a shape (an octave is no
  new note). A chord without room in the track's `REGISTER`, or whose new notes would meet a note that still sounds, stays as
  the engine played it. Without a chord that follows it, `VOICING` warns `mgl.compile.no_effect`.
- `CADENCE` (repeatable) is checked against the chords at the given bar (default: the last bar) and shapes the ENGINE
  notes on the last chord of that bar every time a section plays it. The target is the tonic for AUTHENTIC, PLAGAL
  and DECEPTIVE (DECEPTIVE: the tonic of the preceding dominant, a tone of the deceptive chord) and the dominant's
  root or fifth for HALF. Lead, winds and brass tracks land their last note of the cadence chord on the nearest
  target pitch and hold it to the chord's end; for AUTHENTIC and DECEPTIVE the note before it steps in from the
  leading tone or scale degree 2. Bass tracks play the chord root at the start of the cadence chord and, except for
  HALF, of the chord before it. Chord, pad and other pitched tracks put the target on top and the root at the bottom of
  the cadence chord's attack. Drums, THEME, PHRASE and PATCH notes are not changed. Validation warns
  `mgl.compile.no_effect` only when no section playing the harmony reaches a goal bar with a pitched ENGINE track. A
  track whose `REGISTER` has no room for the target misses it: `compile` and `validate --lint` then name the cadence
  as declared but not realised (`lint.harmony.cadence_not_realised`); a wider `REGISTER` helps.
- `MODULATE` (repeatable) changes the key from the given bar on, so later roman numerals resolve in the new key. The
  compiler also writes a song key change (MIDI key signature, MusicXML key, project key map) at the score bar where the
  key in force changes, including the return to the plan key when a progression cycles; a change at the first bar sets
  the song key. The notes do not depend on these key changes.
- `LOCK BAR n` or `LOCK BARS a..b` (repeatable) protects harmony bars from changes by tools and agents.

```mgl
MGL 1
KEY C_MAJOR
SECTION A 6 BARS
SECTION B 4 BARS { HARMONY turn }
HARMONY main { [ C | Am ] x2 | F G | C; VOICING DROP2; CADENCE AUTHENTIC AT BAR 6; LOCK BAR 1; LOCK BARS 5..6 }
HARMONY turn { I | vi | IV | V7; CADENCE HALF; MODULATE G_MAJOR AT BAR 3 }
TRACK KEYS { ENGINE comp_block; ROLE PIANO; REGISTER C3..D5 }
```

### THEME

```text
theme     = "THEME" name [ "FROM" name ] "{" titem { ";" titem } [";"] "}" ;
titem     = "MOTIF" ( pitch | "R" ) { pitch | "R" }
          | "INTERVALS" pitch ( Integer | "R" ) { Integer | "R" }
          | "RHYTHM" duration { duration }
          | "DEVELOPMENT" ( NONE | SEQUENTIAL | INVERSION | RETROGRADE | RETROGRADE_INVERSION
                          | AUGMENTATION | DIMINUTION | FRAGMENTATION )
          | "TRANSFORM" transform ;
transform = TRANSPOSE Integer | INVERT pitch | RETROGRADE | AUGMENT ratio | DIMINISH ratio
          | FRAGMENT Integer ".." Integer ;
ratio     = Integer | Fraction (positive, no dots or tuplets) ;
```

`MOTIF` lists pitches (`R` is a rest); `INTERVALS` gives a start pitch and semitone steps from the previous
sounding pitch (-127..127, `R` is a rest). `RHYTHM` gives one duration per motif item. `FROM` derives a theme from
another; `TRANSFORM` is repeatable and applied in order. `DEVELOPMENT` develops every second statement of the theme
when a track plays it. `MOTIF`, `INTERVALS`, `RHYTHM` and `DEVELOPMENT` may appear once each.

### PHRASE

```text
phrase = "PHRASE" name "{" pitem { ";" pitem } [";"] "}" ;
pitem  = "REST" duration | name { transform } ;
```

A phrase concatenates themes and other phrases, each optionally transformed (transform words follow the name
without `TRANSFORM`), with `REST` gaps. A track plays a phrase with `THEME <phrase>`.

```mgl
MGL 1
KEY D_MINOR
SECTION A 9 BARS
THEME MAIN { MOTIF D5 F5 R A5 G5; RHYTHM 1/4 1/8 1/8 1/4 1/4; DEVELOPMENT SEQUENTIAL }
THEME CELL { INTERVALS D5 3 R -4 2; RHYTHM 1/8 1/8 1/8 1/8 1/8 }
THEME VAR FROM MAIN { TRANSFORM TRANSPOSE 5; TRANSFORM INVERT D5; TRANSFORM AUGMENT 3/2; TRANSFORM FRAGMENT 1..3 }
THEME BACK FROM CELL { TRANSFORM RETROGRADE; TRANSFORM DIMINISH 2 }
PHRASE LINE { MAIN; CELL TRANSPOSE 5 RETROGRADE; REST 1/16; BACK; VAR; REST 1/4 }
TRACK LEAD { ROLE LEAD; THEME MAIN }
TRACK ANSWER { ROLE LEAD; THEME LINE }
```

### TRACK

```text
track = "TRACK" name "{" kitem { ";" kitem } [";"] "}" ;
kitem = "ENGINE" Identifier
      | "ROLE" word
      | "FOLLOW" ( "HARMONY" [ Identifier [ SNAP | TRANSPOSE ] ] | "TRACK" name )
      | "REGISTER" pitch ".." pitch
      | "THEME" name
      | "VARIATION" number
      | "PARAM" Identifier "=" number
      | "SECTIONS" name { "," name }
      | "CHANNEL" Integer
      | "PROGRAM" Integer
      | "INSTRUMENT" name
      | "DENSITY" number
      | "IN" name "{" oitem { ";" oitem } [";"] "}" ;
oitem = "ENGINE" Identifier | "THEME" name | "DENSITY" number | "VARIATION" number
      | "PARAM" Identifier "=" number | "MUTE" ;
```

- `ENGINE` names a registered generator; a track without an engine plays its `THEME` (a theme or a phrase) or stays
  empty unless patched.
- `ROLE` is the musical role (`BASS`, `LEAD`, `PAD`, `PIANO`, `DRUMS`, `ARPEGGIO` ...). `REGISTER low..high` bounds
  the pitches. `CHANNEL` is the MIDI channel 1..16, `PROGRAM` the GM program 0..127, `INSTRUMENT` an instrument by
  name (`electric_bass`, `synth_lead`).
- `FOLLOW HARMONY [name [SNAP|TRANSPOSE]]` on a theme track bends the theme to the chords (SNAP moves strong-beat
  notes to chord tones, TRANSPOSE moves the theme with each chord root). `FOLLOW TRACK t`, and FOLLOW HARMONY on an
  engine track that names another harmony than its sections play or a mode, change no note and warn `mgl.compile.no_effect` (MG-1401).
- `VARIATION v` moves about v/2 of engine notes to neighbouring chord tones; `DENSITY` (0..1) thins engine notes;
  `PARAM name = value` sets an engine parameter (repeatable, each name once).
- `SECTIONS a, b` limits the track to those sections. `IN <section> { ... }` overrides the engine, theme, density,
  variation or parameters in one section, or silences it with `MUTE`. `IN` and `PARAM` are repeatable; every other
  item may appear once.

```mgl
MGL 1
KEY A_MINOR
TEMPO 100
SECTION VERSE 4 BARS { TYPE VERSE }
SECTION CHORUS 4 BARS { TYPE CHORUS }
HARMONY main { Am | F | C | G }
THEME HOOK { MOTIF A4 C5 E5 D5; RHYTHM 1/4 1/4 1/4 1/4 }
THEME TUNE { MOTIF E4 G4 A4 G4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER A1..A2; CHANNEL 2; PROGRAM 33; DENSITY 0.8; VARIATION 0.2; SECTIONS VERSE, CHORUS; IN CHORUS { DENSITY 1 } }
TRACK LEAD { ROLE LEAD; THEME TUNE; INSTRUMENT synth_lead; FOLLOW HARMONY main SNAP; IN CHORUS { THEME HOOK } }
TRACK LINE { ENGINE contour_arch; ROLE LEAD; REGISTER C5..C6; PARAM rest = 0.1; IN VERSE { MUTE }; IN CHORUS { ENGINE contour_wave; VARIATION 0.4; PARAM rest = 0.2 } }
TRACK ARP { ENGINE arp_up; ROLE ARPEGGIO; REGISTER A5..A6 }
```

### PATCH

```text
patch = "PATCH" "TRACK" name range "{" op { ";" op } [";"] "}" ;
op    = "CLEAR" [ NOTES | CONTROLS | ALL ]
      | "NOTE" pitch "AT" position "LENGTH" duration [ "VELOCITY" Integer ] [ "ARTICULATION" art ]
      | "VELOCITY" Integer
      | "ARTICULATION" art
      | "CC" Integer "=" Integer "AT" position
      | "BEND" Integer "AT" position ;
art   = NORMAL | STACCATO | LEGATO | ACCENT | TENUTO | MARCATO ;
```

A patch writes exact events into a bar region of a track after generation; locked material is never changed.
`CLEAR` alone clears everything in the region (`ALL`). `VELOCITY` (1..127) and `ARTICULATION` without `NOTE` apply to
every unlocked note of the region. `STACCATO`, `LEGATO`, `ACCENT`, `TENUTO` and `MARCATO` are each a mark for the score and for
instruments with key switches; it doesn't change length or velocity. For a short note write a shorter `LENGTH`, for an accent
a higher `VELOCITY`. Compile says so in one note, `mgl.compile.mark_only`. `CC n = v` writes controller n (0..127) with value v (0..127); `BEND` writes a pitch bend
-8192..8191. A patch needs at least one operation.

```mgl
MGL 1
TEMPO 100
SECTION A 4 BARS
TRACK LEAD { ROLE LEAD; PROGRAM 73 }
PATCH TRACK LEAD BARS 1..2 { CLEAR NOTES; NOTE C5 AT BAR 1 LENGTH 1/4 VELOCITY 96 ARTICULATION ACCENT; NOTE E5 AT BAR 1 BEAT 2 LENGTH 1/8t3:2; CC 64 = 127 AT BAR 2; BEND -512 AT BAR 2 BEAT 3 }
PATCH TRACK LEAD BAR 1 { VELOCITY 80; ARTICULATION LEGATO }
PATCH TRACK LEAD BAR 3 { CLEAR }
```

### Keyword index

All 53 reserved keywords of `src/mgl/lexer.cpp`, with where each is used.

| Keyword | Used in |
|---|---|
| `ARTICULATION` | PATCH operation and NOTE option |
| `AT` | TEMPO, METER, CADENCE, MODULATE, NOTE, CC, BEND positions |
| `BAR` | positions, SECTION length (`1 BAR`), LOCK and PATCH ranges |
| `BARS` | SECTION length, LOCK and PATCH ranges |
| `BEAT` | positions (`AT BAR n BEAT b`) |
| `BEND` | PATCH pitch bend |
| `BPM` | optional unit after TEMPO |
| `CADENCE` | HARMONY item |
| `CC` | PATCH controller event |
| `CHANNEL` | TRACK item |
| `CLEAR` | PATCH operation |
| `COMPOSITION` | statement (title) |
| `DENSITY` | TRACK item and IN override |
| `DEVELOPMENT` | THEME item |
| `ENERGY` | SECTION item |
| `ENGINE` | TRACK item and IN override |
| `FOLLOW` | TRACK item |
| `FROM` | THEME derivation |
| `HARMONY` | statement, SECTION item, FOLLOW target |
| `IN` | TRACK section override |
| `INSTRUMENT` | TRACK item |
| `INTERVALS` | THEME item |
| `KEY` | statement |
| `LENGTH` | PATCH NOTE duration |
| `LOCK` | HARMONY item |
| `METER` | statement |
| `MGL` | header |
| `MODULATE` | HARMONY item |
| `MOTIF` | THEME item |
| `MUTE` | IN override |
| `NOTE` | PATCH operation |
| `PARAM` | TRACK item and IN override |
| `PATCH` | statement |
| `PHRASE` | statement |
| `PICKUP` | statement |
| `PPQ` | statement |
| `PROGRAM` | TRACK item |
| `REGISTER` | TRACK item |
| `REST` | PHRASE item |
| `RHYTHM` | THEME item |
| `ROLE` | TRACK item |
| `SECTION` | statement |
| `SECTIONS` | TRACK item |
| `TEMPO` | statement |
| `TENSION` | SECTION item |
| `THEME` | statement, TRACK item and IN override |
| `TO` | SECTION ENERGY ramp |
| `TRACK` | statement, FOLLOW target, PATCH target |
| `TRANSFORM` | THEME item |
| `TYPE` | SECTION item |
| `VARIATION` | TRACK item and IN override |
| `VELOCITY` | PATCH operation and NOTE option |
| `VOICING` | HARMONY item |

Contextual words that are not reserved (identifiers, any case): the enum values listed above, the repeat count
`x<N>`, `R` (rest), `SNAP`/`TRANSPOSE` after `FOLLOW HARMONY name`, the transform operations and `NOTES`,
`CONTROLS`, `ALL` after `CLEAR`.

### Diagnostics

Parse errors carry codes such as `mgl.parse.expected`, `mgl.parse.unexpected_token`,
`mgl.parse.duplicate_statement`, `mgl.parse.duplicate_item`, `mgl.parse.unclosed_block`, `mgl.parse.too_deep`,
`mgl.parse.bad_repeat`, `mgl.parse.bad_key`, `mgl.parse.bad_meter`, `mgl.parse.bad_duration`,
`mgl.parse.bad_beat`, `mgl.parse.bad_pitch`, `mgl.parse.bad_chord`, `mgl.parse.bad_enum`,
`mgl.parse.bad_identifier` and `mgl.parse.bad_interval`, plus the `mgl.lex.*` codes. Statement errors resynchronize
at the next statement keyword or a later line; item errors at `;`, `}`, the next item keyword or a later line.
After parsing, the document is re-validated against the schema and the semantic rules (`midigenesis mgl validate`).
