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

# Results (runs 2026-12-22, 17:09 to 17:30 EST)

**Second run.** The checks gave the same rows. In parts A and B, 3 of 299 and 9 of 28 result files differed. The cause: warning texts are stored with the name of the run
folder. With that name masked nothing differs; all notes and all metric values are the same (`scripts/why.py`). No plan was refused and no engine was without notes.

## RP-221
**10 of the 12 checks are valid** (S01 to S06, S09 to S12): each gives "pass" on its planted pass and "fail" on its planted fail. **S07 and S08 are not run: no command
checks them.** The second run agrees. These are single planted files; they show that a check can see one clear fault, not how often it is wrong.

| What gets through | Seen | Source (build a9fe87a1e0) | Open id |
| --- | --- | --- | --- |
| **S03b (find).** The same pitch overlaps on one channel, in two tracks. `midigenesis validate c1/S03b-F.mid`: exit 0, no line | twice | `src/core/validate.cpp:101`, the memory of sounding pitches is made anew for each track | none found |
| **S05b (find).** A note rings past the declared end. `midigenesis adherence c1/S05b-F.mid --brief c1/S05b-F.brief.json --findings`: no `form.extra_bars` | twice | `src/analysis/findings.cpp:389`, only the start of a note counts | none found |
| **S07.** The tempo changes in the middle of a bar. `midigenesis validate c1/S07-F.mid`: exit 0, no line. The metre is checked (S07b valid) | twice | `src/midi/smf.cpp:712-726` stores the tempo at any tick; `:757` is for the metre only | none found |
| **S08.** One track uses two channels. `midigenesis validate c1/S08-F.mid`: exit 0, no line; the file is read as 2 tracks without a word | twice | `src/midi/smf.cpp:955`, one track per channel, no warning | MG-1606 (closest: split "or the loss flagged") |

- S03b matters for playback: on one channel a synthesizer cannot tell which note an end belongs to. I did not play it.
- S12: the commit is refused (exit 7, `ws.service.locked`, song unchanged) for a changed note, a changed program and a changed channel.
- Read in the code only, not run: `gate.lock_violated` (`src/analysis/analysis.cpp:104-112`) compares only the notes of a locked track, not its program or channel.
- "None found" means a word search in the open entries of main's ledger; the wording there may differ.

## RP-729, part A: 299 engines, seeds 1 to 8

| What the seed changes | Engines |
| --- | --- |
| The list of pitches | 226 (76%, 95% interval 70% to 80%) |
| Only starts or lengths | 3 (comp_comping, gv_correlated_timing, rg_additive_grouping) |
| Only loudness | 9 (among them comp_block, pad_voice_led, bass_walking, bass_pedal) |
| Nothing | 61, exactly the 61 that the program calls "independent" |

- Median note change per engine: 0 in 70 engines, under 0.1 in 7, 0.1 to 0.5 in 31, 0.5 to 0.9 in 80, 0.9 or more in 111. 199 engines give eight different versions.
- By role, median of all engines of the role: lead 0.89 (n = 188), strings 0.86 (14), piano 0.47 (39), arpeggio 0.49 (14), bass 0.12 (14), drums 0.10 (14), pad 0.09 (6). Brass,
  winds and guitar (3 each) 0.98, 0.97 and 0.82; percussion (1) 0.
- The interval treats the engines as a sample; they are the whole list of this build, at one setting and one chord row.

## RP-729, part B: 28 songs

Share of notes changed, median over the songs (smallest to largest):

| Form | Another ... | Whole song | Tracks with the tune | The rest |
| --- | --- | --- | --- | --- |
| Written hook | seed | 0.055 (0 to 0.495) | **0 in all 28** | 0.059 (0 to 0.522) |
| Written hook | hook version | 0.045 (0.010 to 0.293) | 0.575 (0.103 to 0.778) | 0 |
| Written hook | tune of another song | 0.084 (0.016 to 0.372) | 0.961 (0.152 to 1.000) | 0 |
| Written hook | engine in one part | 0.290 (0.061 to 0.732) | 0 | 0.318 (0.067 to 0.877) |
| No written hook | seed | 0.173 (0.088 to 0.513) | 0.494 (0.402 to 0.669) | 0.059 (0 to 0.522) |
| No written hook | engine in the tune parts | 0.147 (0.056 to 0.419) | 0.874 (0.630 to 1.000) | 0 |

- Written hook: the seed changes fewer notes than another hook in 15 of 28 songs (interval 34% to 72%: no clear order), fewer than another engine in 25 of 28 (72% to 98%).
- No written hook: fewer than another engine in 12 of 28 (24% to 63%: no clear order).

**Are seeds a useful choice by the rule?**

| Form | 24 plans (18 needed) | Album plans (3 of 4 needed) | Answer |
| --- | --- | --- | --- |
| Written hook | 2 of 24 (1% to 27%) | 0 of 4 (0% to 60%) | **not useful** |
| No written hook | 20 of 24 (63% to 95%) | 1 of 4 (1% to 81%) | **not met**: the plans pass, the album plans do not |

- No song was "not estimable". Six to 12 of the 12 metrics moved in a song.
- The rule compares metric values, not music. The hook and engine versions are my choice; other versions give other shares.
- The songs without a hook are the same songs with the tune taken out by my rule. They are not songs somebody wrote that way.

**Not planned, looked at after the results** (`scripts/look.py`): with a written hook, 7 of 28 songs have the same notes and the same 12 metrics at all four seeds (main-10, 11, 12, 14,
22, 23, 24); in 5 of them the loudness is the same too, so the seed changes no note at all. In 8 of the other 21 only drum notes change. The 28 plans use 27 engines; of their 20 pitched
engines 6 change pitches with the seed in the setting of part A. My note counts equal those of `studio smf diff --what notes` in 27 of 28 pairs. In main-13 I count 56 common notes and the program 55: a pad
starts a pitch that still sounds, and the exported file cannot keep that (a known loss, X5 in the paper).

## What this means for two older statements
- "With hooks in the plan, seeds change only accompaniment" (`docs/lab/ep-pilot/REPORT.md:125-126`): **holds** for notes in 28 of 28 songs. "Measure the same at every seed" holds
  for these 12 metrics in only 7 of 28.
- "Most engines ignore the seed for pitch": **does not hold** for the engine list (226 of 299 change pitches). It holds for the pitched engines these 28 plans use (14 of 20 do not).

## Papers: sentences to look at (not edited)
No sentence is contradicted outright. Two could be made exact:
1. `docs/lab/paper/technical-report.md:2781`. Old: "guard values identical across seeds 1-3 (seeds give no selection signal)". Proposed: "guard values identical across seeds 1-3 in these 4
   plans (no selection signal from these guards). On a later build, 12 metrics were the same at four seeds in 7 of 28 plans with a written theme; the theme notes were the same in all 28."
2. `docs/lab/paper/manuscript.md:2215` (CS-4). Old: "Candidate; a 0 USD option". Proposed: "Seed against engine and theme: exploratory answer for 28 plans on a later build
   (`research-review-audit/rp221-rp729-checks-and-seeds.md`); the share that comes from the plan is open".

## Not checked
Other builds; more than 8 (part A) or 4 (part B) seeds; other engine settings, keys and metres in part A; false alarms and misses of the 12 checks on real songs; whether anybody hears
a difference. RP-221 stays open for S07 and S08. RP-729 is answered for these songs and this rule.
