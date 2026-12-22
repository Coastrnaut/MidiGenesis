# RP-221 and RP-729: twelve symbolic checks, and are seeds a useful choice once hooks are written?

Offline, 0 USD, no model or network call. Exploratory: no registered entry, no claim that one song or engine is better, and nothing was listened to. A share of changed notes
is not a judgement of quality. The part up to "Results" was written before the first real result (2026-12-22, 17:05 EST; the paragraph "Scripts" 17:09).

## Program and inputs
- Drop `build-proto-a9fe87a1e0` (not gated). Copies checked against its SHA256SUMS: `midigenesis.exe` `6bb82e9b845e3438...`, `midigenesis_ws.exe` `1de19ec2948aa868...`.
- Songs of RP-729: the 28 plans of `rp601-rp606-rp214-seed-spread.md` (24 plans main-01 to main-24 and 4 album plans), checked against the repository. Hash list
  `inputs.sha256`: `0cb8674185d0413322f74d61f56c5ad639c240ed6e8d405fb94d6358d7a0d634`. RP-221 uses only its made fixtures.
- Work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-16/`. One program at a time, 120 s limit, batches of about a minute, none while the QUIET file exists or four other
  research programs run.

## RP-221: the list of checks (binding version 1, dated 2026-12-22)
Question: does each check say "pass" on its planted pass and "fail" on its planted fail? This is the binding that `after-t6/rp-221-symbolic-checks.md` and its deviation 001
ask for. Rules, base song B and the 24 fixtures stay as written there. The commands were found by reading the source and the help text only; **no fixture has run through any
command yet.** "Raw" is a MIDI file written event by event with `studio smf write` and read back with a reader of my own first. "Plan" is an MGL plan with exact notes.

| Id | Form | Command | Fail when | Pass when |
| --- | --- | --- | --- | --- |
| S01 note without end | raw | `midigenesis validate F.mid` | a line `import.dangling_note_on` | no such line, exit 0 |
| S02 length 0 | raw | the same | `import.zero_length` | no such line |
| S03 same pitch overlaps on a channel | raw | the same | `score.overlap` | no such line |
| S04 velocity 1 to 127 | plan | `midigenesis mgl validate PLAN` | exit not 0 and an error that names the velocity | exit 0 |
| S05 nothing after the declared end | raw | `midigenesis adherence F.mid --brief B.json --findings` (one section of 2 bars) | finding `form.extra_bars` | no such finding |
| S06 drum pitches in the map | raw | `midigenesis_ws studio sound check F.mid --keymap K.json --json` (lane `drums`: 36, 38, 42; lane `lead`: 0 to 127) | outcome `fail` | outcome `pass` |
| S07 tempo and metre only at bar starts | raw | none for tempo | - | - |
| S08 one channel per track | raw | none | - | - |
| S09 declared range | plan | `mgl compile` to a project, then `adherence --brief --findings` (`role_ranges`: lead 55 to 79) | `register.out_of_range` | no such finding |
| S10 only notes of the scale | plan | the same (`key` C major, `chromaticism` none) | `pitch.out_of_key` | no such finding |
| S11 largest leap | plan | `mgl compile` (`MAX_LEAP 12`) | `mgl.compile.max_leap` | no such line |
| S12 locked track unchanged by an edit | plan, workspace | `midigenesis_ws command`, `change.commit` of the edited song, `lead` locked | exit 7, `ws.service.locked`, song unchanged | the edit is stored |

- **Status:** valid = both planted files get the right label. Invalid = one does not; it then stays invalid under this version. A check without a command is "not run (no
  executor)", never a pass. A check that lets its planted fail through is a find.
- **Extra planted cases, new and dated today.** They test the part of a rule that the first pair leaves out, and are reported apart: S01b an end without a start. S03b the same
  pitch overlaps on one channel, but in two tracks. S05b a note starts inside bar 2 and ends after the declared end. S07b the metre changes in the middle of a bar (`validate`,
  `import.meter_misaligned`), with a pass file where it changes at bar 2. S12b only the program of the locked track changes. S12c only its channel changes.
- S07-F and S08-F are also given to `validate`, to see whether it says anything. This does not make it their check.
- What I expect from the source: S03b and S05b are missed.
- S12 is a refusal by the program, not a report on two files. Overlaps with registered entries E07 and E49 are named in the older list; nothing here replaces them.
- No song is checked: the older protocol allows only the song list of the MIDI lane, and I have none.

## RP-729, part A: how much does each engine change with the seed?
Every engine of `midigenesis strategies` (299): one track, 16 bars, `C | G | Am | F`, C major, 120 bpm, the first role in the list, no other setting, seeds 1 to 8. For each of
the 28 pairs of seeds: **note change = 1 - notes in both / notes in the larger file**; the same note means same start, length and pitch. Per engine: median, smallest and
largest. Beside it: does the list of pitches change at all, do only the starts or lengths change, or only the loudness? Engines that refuse or write no note alone are listed
apart, with no value. Controls: a file against itself gives 0; one changed pitch gives more than 0; an engine that the program calls "independent" of the seed must
give 0 (if not, a find).

## RP-729, part B: another seed, another hook, another engine, in the same songs
Each song in two forms. **Written hook:** the plan as it is; all 28 have a THEME. **No written hook:** the same plan without its THEME and PHRASE lines; each track that
played one gets `contour_arch` (`comp_comping` if its role is PIANO). All 28 songs without a hook are therefore made by me by this rule.

| Kind | Four versions | Form |
| --- | --- | --- |
| Seed | seeds 1, 2, 3, 4 | both |
| Hook | the first THEME of the plan as written; turned upside down in scale steps around its first note; moved later by an eighth; pitches of its second half in reverse order (if that changes nothing, one scale step up) | written hook |
| Engine | one part gets its own engine and the next three of a fixed list | both |

- All hook and engine versions use seed 1. A theme made `FROM` the first one follows it. Hook form, engine kind: the first pitched part with an engine that is no bass, else the
  first bass. Form without a hook: the parts that got `contour_arch`.
- Engine lists (taken in a circle): piano and chords: comp_block, comp_comping, comp_broken, comp_alberti, comp_ostinato. Pad: pad_voice_led, pad_evolving_sparse,
  drone_fifths, ambient_texture. Arpeggio: arp_up, arp_updown, arp_random, arp_evolving. Bass: bass_root_fifth, bass_octave, bass_syncopated, bass_walking, bass_pedal.
  Lead: contour_arch, contour_wave, contour_descending, contour_inverted_arch.
- **Another tune** (apart, note change only): the first THEME is replaced by the first THEME of the next song in the list, moved to the key by whole semitones (the shorter way).
- **Read 1, note change:** each of the three changed versions against the first one, over all notes of the song (drums included), and over the written tune and the rest apart.
  Per song the mean of the three; per kind median and range over the songs, and in how many songs the seed changes fewer notes than the hook and than the engine.
- **Read 2, spread:** the 12 metrics of RP-214 (`studio metrics batch --all`), SD over the four versions of each kind.
- **Rule.** In one song, seeds are a useful choice if their SD is at least half the SD of the hook versions and at least half that of the engine versions, on at least half of the
  metrics. Metrics that do not move in any kind are left out; a song without a moving metric is "not estimable". **Overall "useful" needs at least 3 of the 4 album plans** (as
  in the older protocol) **and, for the 24 other plans, at least 18.** In the form without a hook only the engine is compared. Exact 95% intervals for the shares.
- This can say how many notes and metric values a choice moves. It cannot say which choice gives a better song. More change may be worse.

## Checks, planted failures, second run
Tried on made-up plans first: a copy gives 0 in all reads; one moved note is counted once; a made-up song where only the seed moves notes gives "useful", one where the seed
moves nothing gives "not useful"; upside down twice gives the tune back. My count is compared with `studio smf diff --what notes` on 28 real pairs. Everything runs twice in
separate folders; a difference voids the result until it is explained. A plan that does not compile is listed and its kind left out for that song.

## Changes from the older protocols
1. RP-221: raw files and declared values as in deviation 001, but for S09 and S10 the declared value is in the brief file, because a plan has no field for it that the program
   checks. S12 is bound to the commit command.
2. RP-729 A: pairs are counted by my script, not by 28 calls of `smf diff` per engine (8,372 calls); the formula is the same.
3. RP-729 B: 28 songs instead of 4; the album rule stays and is reported apart. The engine kind changes an accompaniment part in the hook form, because the lead plays the
   tune there. The form without a hook and "another tune" are new, as the brief of this group asks.

**Scripts** (work folder, `scripts/`): `lib16.py` `65fd561851706ec306b3cb95ce55453eb7532aa23a6c0bf085073e66b7e11fb0`, `checks.py` `1cb011c3ee6eef48f7b39637e0456f18d94948b0c65483effea07d0c0964fa2b`,
`engines.py` `76cddb286a15fc3244d15b659360de0955bf3910f15b3f0c6c9c3f8a6a3317b2`, `kinds.py` `bb57d40d0607549d33eb5b18117b6b98b14ecd9c47f17bf7044607f55b99d21e`.
Tried on made-up plans only. The checks script ran on another tune (D minor) with the same kinds of planted fault, so I had seen how each command answers before the real
fixtures ran; no command or mapping was changed after that. Two mistakes of mine were mended: the raw files had no track names, and one planted change was no change.
"Pitches change" means that the list of pitches in playing order differs, also when a note is only added or left out.
