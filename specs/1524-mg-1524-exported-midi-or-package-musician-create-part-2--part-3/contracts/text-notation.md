# Contract: text notation files

CLI: `midigenesis export SONG --dir DIR [--name N] --text-notation` → bundle also has `score.abc`, `score.ly`; stdout line
`text_notation: score.ly score.abc voices=<n> moved_to_grid=<n> drums_left_out=<n> key_changed=<0|1>`. Refusals exit 6 with
`[notation.empty]` or `[notation.meter]`, nothing written.

score.abc:
```text
%abc-2.1
% MidiGenesis text notation: pitches and rhythm only (dynamics are in score.musicxml)
X:1
T:<title>
M:<n>/<d>
L:1/16
Q:1/4=<bpm, rounded>
K:<key>            e.g. C, Dm, D dor (last header field)
V:1 name="<part>" clef=<treble|bass>
<notes, one bar per '|', ties '-', rests z, inline [M:..] [Q:..] at changes>
```

score.ly:
```text
\version "2.24.0"
% MidiGenesis text notation: ...
\header { title = "<title>" }
\score { << \new Staff \with { instrumentName = "<part>" } { \clef <c> \key <k> \<mode> \time n/d \tempo 4 = <bpm> <notes with | bar checks> } ... >> \layout { } }
```
