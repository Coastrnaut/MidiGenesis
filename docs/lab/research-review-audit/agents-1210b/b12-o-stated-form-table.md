# b12: Protocol O stated-form table (rulings §34 O-g)

Written 2026-12-10 from the brief texts only, before any O song is read. Outcome-blind: no result.json, run log
outcome, MGL, MIDI or metric was opened. Research has seen no O outcome.

## 1. Sources

| Source | Role | sha256 |
|---|---|---|
| C:/GIT/MidiGenesis-out/midi/briefs/m-batch-briefs-v1.txt | the 20 briefs (`id\|brief text`, LF, one per line) | 76e4d18c3718e9c89ccb1770d57863eee99ee2923746566af2a92dd8a1d86994 |
| C:/GIT/MidiGenesis-tmp/m3-briefs.txt | M3 driver input; byte-identical to the file above (cmp) | 76e4d18c3718e9c89ccb1770d57863eee99ee2923746566af2a92dd8a1d86994 |
| C:/GIT/MidiGenesis-tmp/m3-after-m2.sh | M3 call: `mrun.sh M3 45.00 0 m3-briefs.txt "4 5" high 180` | 93615c0f270bffb55dbcd0f05260c9be40c7f16f0fd764f271a78f3539d31312 |
| C:/GIT/MidiGenesis-tmp/mrun.sh | M3 driver; passes the brief text as `--brief` and 180 as `--duration` | ae64dbe570b47c6f9de022bf768fa665fba8dafe37b722cd1376efc63e0bb8a5 |
| docs/lab/research-review-audit/midi-frozen-vs-optimised-draft.md | protocol O (guard wording, §2 and §5) | ef0f687fa832b59c6afc658ea51661a70d133e5cf45ea4c70060b27e8cff669a |
| docs/lab/research-review-audit/rulings-2026-12-10.md | §34 O-g | 8ba8d9169f65675cfa28d6ac060a3b0658fc457a6872df7809c526b671fc50da |

The brief file matches the sha256 registered in midi-lane-studies-protocol.md (76e4d18c…86994).

## 2. The guard's own terms

- Protocol O §2 names the guard as "length and section count within the brief's stated form"; §5 calls it "form
  within the brief". It is a guard: reported, never used to pick a winner, never called quality.
- No code implements a guard by that name. `git grep` on origin/chore/reserve-share-midi-quality (3df1337d6) for
  "stated form", "form guard" and similar finds no such check in src/ or tests/. The table below is the reference
  the guard is scored against.
- **Length is stated in no brief.** None of the 20 texts gives bars, seconds or minutes. The only length input is
  the run option `--duration 180` (M3 and O alike, protocol §5). In aisong it sets `brief.durationSeconds`
  (tests/tools/real_validation.cpp:2815 at 3190b5597; :3060 on the quality branch), so it is 180 seconds. It is
  a command option, not brief text. This table does not turn it into a bar count.
- Relative length words in a brief ("long final groove", "short coda") are recorded as stated. They give no number.

## 3. Rules used

- Stated text is copied exactly. Nothing is inferred.
- "Enumerated sections" splits the stated list in its stated order. Where the text itself sets an order
  ("two verses with a hook between them", "three verses with a chorus after each", "second verse and chorus"),
  that order is written out. This is reading, not inference; each such row is marked.
- Where the count depends on a reading the brief does not settle, both readings are given as a range and the row is
  marked "ambiguous". The guard should report against the range, or the owner/PM picks one reading before any O
  song is read.
- "unstated" means the brief says nothing on that element.

## 4. Per-brief table

Pair numbers follow §34 O-f: file order, seed 4 then seed 5.

| # | Brief id | Pairs | Key | Tempo | Metre | Stated form (exact words) | Enumerated sections, stated order | Section count | Length |
|---|---|---|---|---|---|---|---|---|---|
| 1 | lofi-1 | 1-2 | F major | 74 BPM | 4/4 | "built as intro, two verses with a hook between them, and a fading outro" | intro, verse, hook, verse, outro (order set by "between them") | 5 | unstated |
| 2 | pop-1 | 3-4 | C major | 112 BPM | 4/4 | "built as intro, verse, pre-chorus, chorus, second verse and chorus, bridge and a final double chorus" | intro, verse, pre-chorus, chorus, verse, chorus, bridge, final double chorus | 8 or 9 (ambiguous: "double chorus" as one section or two) | unstated |
| 3 | house-1 | 5-6 | A minor | 122 BPM | 4/4 | "built as intro, groove, breakdown, build and a long final groove" | intro, groove, breakdown, build, final groove | 5 | unstated ("long" final groove, no number) |
| 4 | ambient-1 | 7-8 | D major | 64 BPM | 4/4 | "built as a slow swell, a calm middle section and a dissolving ending" | swell, middle section, ending | 3 | unstated |
| 5 | funk-1 | 9-10 | E minor | 104 BPM | 4/4 | "built as intro, verse, chorus, breakdown and an outro jam" | intro, verse, chorus, breakdown, outro jam | 5 | unstated |
| 6 | jazz-1 | 11-12 | B-flat major | 80 BPM | 4/4 | "built as head, a solo chorus and a return of the head with a short coda" | head, solo chorus, head, coda | 4 (ambiguous: 3 if the coda is part of the returning head) | unstated ("short" coda, no number) |
| 7 | cinematic-1 | 13-14 | C minor | 90 BPM | 4/4 | "built as a quiet opening, a rising build, a full climax and a soft resolution" | opening, build, climax, resolution | 4 | unstated |
| 8 | synthwave-1 | 15-16 | F-sharp minor | 100 BPM | 4/4 | "built as intro, verse, chorus, a solo section and a final chorus" | intro, verse, chorus, solo section, final chorus | 5 | unstated |
| 9 | rock-1 | 17-18 | G major | 120 BPM | 4/4 | "built as intro, verse, chorus, second verse and chorus, bridge and a final chorus" | intro, verse, chorus, verse, chorus, bridge, final chorus | 7 | unstated |
| 10 | dnb-1 | 19-20 | E-flat minor | 174 BPM | 4/4 | "built as intro, first drop, breakdown, second drop and outro" | intro, drop, breakdown, drop, outro | 5 | unstated |
| 11 | reggae-1 | 21-22 | A major | 76 BPM | 4/4 | "built as intro, verse, chorus, dub-style break and a final chorus" | intro, verse, chorus, break, final chorus | 5 | unstated |
| 12 | folk-1 | 23-24 | D major | 96 BPM | 3/4 | "built as intro, three verses with a chorus after each, and a quiet ending" | intro, verse, chorus, verse, chorus, verse, chorus, ending (order set by "after each") | 8 | unstated |
| 13 | techno-1 | 25-26 | G minor | 128 BPM | 4/4 | "built as intro, main groove, breakdown, rebuild and outro" | intro, main groove, breakdown, rebuild, outro | 5 | unstated |
| 14 | rnb-1 | 27-28 | E-flat major | 86 BPM | 4/4 | "built as intro, verse, pre-chorus, chorus, second verse and chorus, bridge and outro" | intro, verse, pre-chorus, chorus, verse, chorus, bridge, outro | 8 | unstated |
| 15 | latin-1 | 29-30 | A minor | 98 BPM | 4/4 | "built as intro, verse, chorus, piano break and a final double chorus" | intro, verse, chorus, piano break, final double chorus | 5 or 6 (ambiguous: "double chorus" as one section or two) | unstated |
| 16 | trap-1 | 31-32 | C-sharp minor | 140 BPM | 4/4 "(half-time feel)" | "built as intro, hook, verse, hook and outro" | intro, hook, verse, hook, outro | 5 | unstated |
| 17 | waltz-1 | 33-34 | A-flat major | 84 BPM | 3/4 | "built as an introduction, theme, a contrasting middle section and a return of the theme" | introduction, theme, middle section, theme | 4 | unstated |
| 18 | chiptune-1 | 35-36 | C major | 150 BPM | 4/4 | "built as intro, level theme, bridge and a looping final theme" | intro, level theme, bridge, final theme | 4 (ambiguous: "looping" states no repeat count; a repeat could be read as more sections) | unstated |
| 19 | gospel-1 | 37-38 | B-flat major | 92 BPM | 4/4 | "built as intro, verse, chorus, a modulation up and a final chorus" | intro, verse, chorus, modulation up, final chorus | 4 or 5 (ambiguous: "a modulation up" as its own section or as a key change into the final chorus) | unstated |
| 20 | idm-1 | 39-40 | D minor | 92 BPM | 4/4 | "built as intro, first section, an evolving middle and a sparse outro" | intro, first section, middle, outro | 4 | unstated |

## 5. What the guard can check from each brief

- **Section count:** all 20 briefs state a section list. 15 give one count. 5 give a range (pop-1, jazz-1,
  latin-1, chiptune-1, gospel-1) until a reading is fixed.
- **Section order:** all 20 state an order. Section names are the brief's words; how a realised section label is
  matched to them is not stated by any brief or by the protocol.
- **Tempo, metre, key:** stated in all 20. Each can be checked exactly against the brief. trap-1 adds "(half-time
  feel)" to 4/4; this states a feel, not a different metre.
- **Length:** not checkable against the brief text for any of the 20. It can only be checked against the run option
  `--duration 180` (seconds), which is the same for every brief and for F and O. If the guard's length part is kept,
  it should say it uses that option, not the brief.
- **Key change:** only gospel-1 states one ("a modulation up"). Its target key and size are unstated. A key check
  for gospel-1 can test B-flat major only for the sections before the modulation.

## 6. Unstated in every brief

Bars, seconds or minutes per song or per section; repeat counts; bars per section; time signature changes (none
stated); tempo changes (none stated); the exact target key after gospel-1's modulation; any fade length
(lofi-1 "fading outro").

## 7. Open points for the PM (before any O song is read)

1. Pick one reading for each of the 5 ambiguous rows, or keep the ranges. Recommended: keep the ranges; the guard
   is descriptive.
2. State that the length part of the guard uses `--duration 180` seconds, since no brief states a length, and name
   the tolerance (none is stated anywhere).
3. Name how realised section labels are matched to the brief's names, or score count and order only.
