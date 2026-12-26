# Contract: words and results of the metre (MG-4310, MG-5030)

One rule for `generate --prompt`, `compose --brief TEXT`, `studio song create` with a new brief, and the brief editor. "none" means that the
text sets no metre; the song then takes the style's metre, or 4/4.

| Words | Metre | Line |
|---|---|---|
| a waltz; A Slow WALTZ for piano; no drums in waltz time | 3/4 | no |
| three-four; a ballad, three four time; a three-four feel; three-quarter time; three beats to the bar | 3/4 | no |
| in six eight; slow piano piece in six eight with strings; six-eighth time; in six-eight, then three-four | 6/8 | no |
| in Seven Eight Time | 7/8 | no |
| a march in two-four; 2 beats per bar | 2/4 | no |
| common time; four beats in a bar | 4/4 | no |
| cut time | 2/2 | no |
| a waltz in 6/8 | 6/8 | no |
| a waltz in five-four | 5/4 | no |
| 1/8 delay on the lead, in 3/4; techno in 3/4 with a 1/8 delay on the lead; in three-four with a 1/16 synth line | 3/4 | no |
| blues in 12/8 feel | 12/8 | no |
| in 1/4 time | 1/4 | no |
| 1/16 hats; techno with a 1/16 synth line; 1/8 delay; 1/4 kick; 1/2 time feel | none | no |
| three four-bar phrases; two-four bars; in four eight-bar sections; a three-four minute song | none | no |
| in two parts; in four and a half minutes; all in one; one two three four | none | no |
| not a waltz; no waltz; not a slow waltz | none | refused |
| funk in seven; in seven with a heavy bass; funk in seven swing; in five like Take Five; in three | none | not read |
| a song in two languages; in five languages; in sixteen steps; in seven or eight bars | none | no |
| a song in compound time; an odd metre, please; five beats to the bar; three-four with strings | none | not read |

The lines (new wording, for the owner):

- not read: `"in seven" in the text is not read as a metre; write it as a fraction, for example 7/8`
- refused: `"not a waltz" is refused, so it gives no metre`
- `generate`, instead of "meter not stated": `notice: meter not read from the text; using 4/4`
- the note of a brief file without a reading number: `its plan keeps the default metre, not "waltz" (3/4)` and
  `"three-four" is not read as the metre`

Where they appear: `generate` prints them, `generate --read-back` and `compose` list them as notes, `studio song create` as warnings. In the
brief editor the first line is the open row of the metre; the second is not shown there.
