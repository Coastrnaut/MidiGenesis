# Contract: drum feel

Setting: a whole percentage, 0 (off) to 100. Largest shift at 100 percent: one fifth of a sixteenth note (24 of 480 ticks per
quarter; 25 ms at 120 BPM).

**Values: convention, not measured.** They follow common teaching for a pop or rock kit and were set by hand.

| Drum role | General MIDI notes | Leans (percent of the largest shift) | Spread | Velocity spread |
|---|---|---|---|---|
| bass drum | 35, 36 | 0 | 30 | 5 |
| snare | 37 to 40 | 25 later | 25 | 6 |
| hi-hat | 42, 44, 46 | 10 earlier | 40 | 10 |
| cymbal | 49, 51, 52, 53, 55, 57, 59 | 0 | 35 | 8 |
| tom | 41, 43, 45, 47, 48, 50 | 10 later | 35 | 7 |
| other | all others, and tuned drums | 0 | 40 | 8 |

| Place in the bar | Share of the shift | Velocity added |
|---|---|---|
| first beat | 25 percent | 4 |
| another beat | 60 percent | 1 |
| half of a beat | 100 percent | -3 |
| in between | 100 percent | -6 |

For a hit: two numbers between -1 and 1 are drawn from the seed and the name "drum-feel/role/place in ticks".

- shift = (lean + first number x spread) x share x largest shift x percentage
- velocity = velocity + (second number x velocity spread + added) x percentage

Both are rounded to whole numbers. Then the limits (amendment 001): a hit stays in its bar; it goes back to its old start when the new
one would touch a locked hit of the same drum or change the order of two hits; a hit that would touch the next one of the same drum ends
there; the velocity stays within 1 to 127. Hits that touched before are left as they are.

| Where | Name |
|---|---|
| command | `midigenesis mgl compile PLAN --out FILE.mid --drum-feel PERCENT` |
| stored song | metadata `mgl.drum_feel`, only when it is not 0 |
| `studio reproduce` | result field `drum_feel`, only when it is not 0 |
| AI tool `rhythm.drums` | argument `feel_percent`; in the provenance `feel_percent` and `feel_values`, only when it is not 0 |
