# Contract: outside part (MG-3795)

`VerbCheck.requestedPart`: "" or "<section words>; <instrument words>" (either side may be missing, then no "; ").
`VerbCheck.outsidePart`: subset of `affectedRanges`, same text and order.

Preview lines, directly after the range list:

```text
Requested part: chorus; bass.
Outside the requested part:
  s1 "Verse" 09 Picked bass bars 1-4
```

or `Nothing outside the requested part changes.`; no line at all when no part was named.

Instrument words: kick, bass drum, snare, hat, hi-hat, hihat, cymbal, tom, conga, bongo, bass, sub, guitar, synth, piano,
organ, clavinet, clav, arpeggio, arp, trumpet, sax, saxophone, trombone, pad, string, choir, brass, horn, drum,
percussion; each also in the plural. A word that matches no lane of the song is ignored.
