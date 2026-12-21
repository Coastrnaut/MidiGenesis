# Contract: TUNING

Text, once per plan, written by the formatter after SCALE:

```text
TUNING EDO19 0 189.474 378.947 505.263 694.737 884.211 1073.684
```

JSON: `"tuning": {"name": "edo19", "cents": [0, 189.474, 378.947, 505.263, 694.737, 884.211, 1073.684]}`

Exported MIDI of a tuned song, for each part that is not on the drum channel:

- its MIDI track holds its notes on one or more channels; no other part uses these channels, and channel 10 is never one;
- each of these channels has at tick 0 the part's program and the controllers of tick 0, and the bend range 2 semitones
  (registered parameter 0, then the null parameter) unless the part sets its own;
- later program changes, controllers and pressure of the part are on each of its channels;
- before a note starts, its channel has the bend of the note's shift plus the part's own bend at that time;
- while a note sounds, only the part's own bend changes its channel's bend;
- at the end each channel returns to the centre.

The written keys are the keys of the score. A song without the record is written as before.

The export report has one line per part that did not fit: "track 2 'Pad': 3 notes could not be tuned, because the file's 15
melodic channels are used".
