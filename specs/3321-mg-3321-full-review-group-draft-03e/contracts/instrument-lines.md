# Contract: instrument lines of `midigenesis generate --prompt`

Printed after the preset line, one per request, in prompt order (programs 1-based, General MIDI names):

```
prompt instrument: choir for chords: realised (program 53 Choir Aahs)
prompt instrument: sitar for lead: fallback to program 82 Lead 2 (sawtooth): no catalogued program for "sitar"
prompt instrument: cello for bass: fallback to program 34 Electric Bass (finger): the bass part already plays electric bass
```

A fallback with no track reads `prompt instrument: harp for guitar: fallback, no guitar track in the song`.
No line when the prompt names no instrument. Printed only; not saved in a project.
