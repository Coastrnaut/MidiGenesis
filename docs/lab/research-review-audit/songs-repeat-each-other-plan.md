# Do our songs repeat each other? Plan (RP-432, near-duplicate part)

Written 2026-12-22, 21:15 EST, before any likeness was counted. Results go to `songs-repeat-each-other.md`. Exploratory: no registered entry, no quality
judgement, no ranking of models. Nothing is listened to. No model, network or paid call. Likeness is no copyright verdict.

## Question

The owner wants new songs, no repeats. How alike are the finished songs in title, key and tempo, form, bass, lead, drums and chords? Where do shared bars come
from: the request (its pocket and hook seeds), the instruction sheet's own example music, or Claude? The last question matters most.

## Songs

528 finished songs (`record.json` says "replied", or `joined.txt` exists), list fixed at 21:08:57 EST: lanes w 276, f 112, g 76, c 61, p 2, m 1. 148 were joined from
pieces; all counts are also given for the songs sent in one piece. Song 2094 is read from the repaired copy. The brief named lanes c, w and g only; f, p and m are finished
songs too, so they are in. Songs 922 to 941 count in totals and are never named. Their 10 requests were each used twice: such a pair is not a repeat and is left out of
all pair counts, but the 10 pairs answer a question of their own (below). All 528 requests carry the same format text and the same example (one hash).
MIDI by `midigenesis.exe midi-export FILE --dialect funk --out X.mid` (check-1996e5c352), one at a time, twice. The program refuses 7 of the 528 texts; those 7 are left out.

**Seen before this plan:** the R22 page (271 of these songs: passages of 8 notes, no whole theme shared, stock figures shared, the example not used), and the text of one song's patterns (1012).
This study adds 257 songs, compares whole bars, allows one changed note, and separates the three sources. RP-432 itself is about the album check; only its near-duplicate part is touched here.

## Measures and limits

- **Bar.** One note per sixteenth step in each lane: the lowest for bass (BASS, SYNB), the highest for lead lanes (GTS, EP, ORGAN, PIANO, TPT, SAX, BONE, SOLO, STRINGS, LEAD, VOX, TALK, VIBES).
  A bass bar counts with 4 or more notes on 2 or more pitches, a lead bar with 4 or more notes on 3 or more pitches.
- **Same bar:** same steps and same distances from its lowest note. So another key, octave or degree still matches.
- **Near bar:** 5 or more notes, and at least 80% the same in step and place in the key (octave left out): one of five notes may differ, not two of six.
- **Stock bar:** bass on at most two pitch classes (root and octave, root and fifth); a lead bar that only climbs or only falls, or moves by steps of at most 2 in equal notes. Counted, but shown apart.
- **Pair score:** bars of one song with a same or near bar in the other, and the reverse; the smaller number, stock bars left out. Pairs are ordered by bass + lead score. The first 30 open pairs are listed.
- **Chance:** the pitches inside every bar change places, rhythm stays (10 shuffles). A pair above the highest shuffled pair is "marked". This baseline is weak: it destroys the habits of the genre.
- **Drums:** a bar with the same kick and snare steps (snare of loudness 60 or more), and the same with the hi-hat. No near match: common bars match by nature.
- **Chords:** estimated from the notes, so it can be wrong. Root = first bass note of the bar; major or minor = the third that sounds longer. Four bars in a row with 3 or more different chords, compared by place in the key.
- **Title:** same words; or two content words shared. **Key and tempo:** same scale and header tempo, against what independent draws would give. **Form:** same bar counts of the sections in order; or one section different.

## Where shared bars come from

1. **The sheet's example.** Every bar of the example song (last section left out), lane by lane: how many songs have that rhythm, those notes, or those loudness letters? Beside it, how often bars *of the same number of hits in the same lane*
   that songs wrote themselves turn up in other songs. If example bars are not more common than such bars, there is no sign of copying. Also the three short examples in the text, the format words and pattern names.
2. **The request.** Bass, kick, and both together against the pocket in the song's own request, and against the pockets of 40 other requests in the same metre. The hook (steps between pitches, with and without rhythm) in the same way.
3. **Every bar found in 2 or more songs** is put in one box: *sheet* (80% like an example bar), else *request* (80% like the own pocket's rhythm, or holding the own hook, in half of its songs or more), else *neither*. The
   boxes are filled a second time with another request's seeds, to show how many land there by chance. "Neither" means a habit of the writer or common property of the genre; the two cannot be told apart here.
4. **The same request given twice** (10 pairs, totals only) against 500 pairs of different requests in the same metre.
5. Patterns of 8 or more events written in exactly the same words in two songs.

**What the answer can be.** Repeats: a pair with a shared theme (4 or more shared bars that are not stock, in bass or lead). Shared habits: single bars. Nothing found. All shares get exact 95% intervals; songs of one lane or model are not independent.
There is no set of songs written without the example, so "copied from the sheet" can only be seen as an excess over like bars.

## Checks

40 planted cases on made-up notes (`toytest.py`): the same line transposed, in another octave, on another degree, with one note changed, with the lowest note changed, all must match; two notes changed or an unrelated line must not; the fast search gives
the same 4,197 pairs as a plain one. 14 planted cases for the two counting scripts (`toyorigin.py`): a song that copies the example 3 half steps up is found in every lane, a song that follows its own pocket and hook is put under *request*. All right.
Everything runs twice, from two exports. Extra looks are labelled "not planned". Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-43/`. sha256:

- `list.json` `53775d1d80e9a2183f203ac1895172e4169b701a0fe3f131b70ea06e90413df8`
- `export.py` `10b3368a7e69d5de6eead9e90c06fd09f71596a52340b97bc6628ee04cda2e97`
- `lib22.py` `cdc7f699e6d38fc5f85993e32e6953662e610b59800b9a2941a1c0bc12d58957`
- `rep.py` `5ff23eed4837e4a5bed2b9b8989d6f280a2fe51f6600a374bcd880da032e4bde`
- `cache.py` `2ff67791977af0f24cd02564fabe28f21b0949ca9d30e0bfe42eb758f5947702`
- `count.py` `b1da4ebc85815b700235692848775c96d4b3cf3d947e142c39ef585be9884935`
- `origin.py` `5f3c168cdf4eeef9fa2d6fac896acf51623789b37b05238b1c29919c96d32746`
- `toytest.py` `551f15feb704df32c9fe3380ef34638677c561b1537f5ea2bea687242237f7fb`
- `toyorigin.py` `8f5d097b8f7f7aa7af4542518b8b37971ac2d31e34168cd53160e39e664536cd`
- `example.mgchart` `fe2bbe628d8c12ffa4dbf0accd1979efc983ccbaacba6e2d39a4790c435cf013`
- `midigenesis.exe` `f0e8f64ac7bd71d825bd03d4cb62a6e4ef02095a0ab4cdbf2dc619ae50acd2a4`

## Amendment 1, 21:26 EST, after the first look at the counts

No measure and no limit changes. Four repairs:

1. **The shuffled baseline was wrong, twice.** Equal bars were shuffled alike in *all* songs, so real repeats stayed repeats. And a scale run, once shuffled, no longer counted as a stock bar: in the lead lanes the
   shuffled songs shared *more* (633 to 745 pairs) than the real ones (315). Now stock bars are taken out before the shuffle, and equal bars are shuffled alike only inside one song. Both results are kept (`shuf-v1.json`, `shuf2.json`).
2. The line "songs with a bar of another song" was wrong (521 of 521: the script made an entry for every song it asked about). Repaired; the same numbers without stock bars are added.
3. **Song numbers.** Lanes f200, f300 and f500 begin at 201, 301 and 501, not at 200, 300 and 500: 610 requests in f300 and f500 equal the request with the next number in the other lanes. For f200 there is no second copy;
   the lane's sheet name says 001 to 200 were used before. So these 109 songs are named one higher than "lane + cell - 1" gives. No closed song is touched.
4. Added, not planned: `extra.py` (loudness letters, several example bars in one song) and `dupreq.py` (repeats among all requests, sent or not).

sha256 now: `cache.py` `588a8e1f4d4050c4b3cd4321a1a99bf8e9bc95776c137fbd2dec24cbf3dffbf6`, `count.py` `fe42afaa298ba5c8e5568e1ee7ae19b582795b5f795f35f98be17c040889f454`, `extra.py` `0bf565413a80ee31ed00a92dfbcfbca7067d9e2b56107faa6a1ba04dd32459ef`, `dupreq.py` `cc8438cab10848369892688c7c56514259251fe212a5b79d2e0f2b1c3c5742fc`.
